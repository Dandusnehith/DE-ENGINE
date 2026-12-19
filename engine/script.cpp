#include "behavior.h"
#include <lua.hpp>
namespace de {
namespace {
// One bounded state per entity. Do not expose filesystem, dynamic loaders,
// protected calls, coroutines or the debug library to gameplay scripts.
void* allocate(void* ctx, void* ptr, size_t before, size_t size) {
    auto& used = *static_cast<size_t*>(ctx);
    if (!ptr)
        before = 0;
    if (!size) {
        used -= before;
        free(ptr);
        return nullptr;
    }
    if (size > 8 * 1024 * 1024 || used - before + size > 8 * 1024 * 1024)
        return nullptr;
    void* p = realloc(ptr, size);
    if (p)
        used = used - before + size;
    return p;
}
void limit(lua_State* l, lua_Debug*) {
    luaL_error(l, "Instruction limit (100000)");
}
const char* bootstrap = R"lua(
local setmeta = setmetatable
setmetatable=nil
local v={}
Vector2={}
function Vector2.new(x,y) return setmeta({x=x,y=y},v) end
function Vector2.zero() return Vector2.new(0,0) end
function v.__add(a,b) return Vector2.new(a.x+b.x,a.y+b.y) end
function v.__sub(a,b) return Vector2.new(a.x-b.x,a.y-b.y) end
function v.__mul(a,b)
    if type(a)=="number" then a,b=b,a end
    return Vector2.new(a.x*b,a.y*b)
end
local self={transform={}}
return function(event,x,y,vx,vy,grounded,tag,dt,score,angle)
    self.transform.position=Vector2.new(x,y)
    self.transform.rotation=angle
    self.velocity=Vector2.new(vx,vy)
    self.grounded,self.otherTag,self.score=grounded,tag,score
    self.playSound,self.burst,self.destroy=false,false,false
    local handler=_G["On"..event]
    if handler then handler(self,dt) end
    return self.transform.position.x,self.transform.position.y,self.velocity.x,self.velocity.y,
      self.score,self.transform.rotation,self.playSound,self.burst,self.destroy
end
)lua";
Frame* context(lua_State* l) {
    return *static_cast<Frame**>(lua_getextraspace(l));
}
int held(lua_State* l) {
    const char* key = luaL_checkstring(l, 1);
    auto* f = context(l);
    lua_pushboolean(l, f && f->held.contains(QString::fromUtf8(key).toUpper()));
    return 1;
}
int tapped(lua_State* l) {
    auto key = luaL_checkstring(l, 1);
    auto* f = context(l);
    lua_pushboolean(l, f && f->pressed.contains(QString::fromUtf8(key).toUpper()));
    return 1;
}
int exists(lua_State* l) {
    auto slot = luaL_checkinteger(l, 1);
    auto* f = context(l);
    lua_pushboolean(l, f && slot >= 0 && slot <= 9 && f->game.exists(int(slot)));
    return 1;
}
double number(lua_State* l, int i, double fallback = 0) {
    auto n = luaL_optnumber(l, i, fallback);
    if (!std::isfinite(n) || qAbs(n) > 65536)
        luaL_error(l, "Expected bounded screen coordinate");
    return n;
}
int cue(lua_State* l) {
    auto f = context(l);
    if (!f || !f->output || f->output->cues.size() >= 12)
        return luaL_error(l, "Sound requires an event (12 cues per tick)");
    auto key = luaL_checkstring(l, 1);
    if (lua_rawlen(l, 1) > 128)
        return luaL_error(l, "Invalid audio asset ID");
    double gain = qBound(0., number(l, 2, 1), 1.);
    f->output->cues.append(Cue{QString::fromUtf8(key), gain, bool(lua_toboolean(l, 3))});
    return 0;
}
int mute(lua_State* l) {
    if (auto f = context(l); f && f->output)
        f->output->muted = lua_toboolean(l, 1);
    return 0;
}
int draw(lua_State* l) {
    auto f = context(l);
    if (!f || !f->output || f->output->ink.size() >= 4096)
        return luaL_error(l, "Draw requires an event (4096 commands per tick)");
    auto kind = static_cast<Ink::Kind>(lua_tointeger(l, lua_upvalueindex(1)));
    auto value = luaL_checkstring(l, 1);
    if (lua_rawlen(l, 1) > 512)
        return luaL_error(l, "Draw string too long");
    double x = number(l, 2), y = number(l, 3), w = number(l, 4);
    double h = kind == Ink::Text ? 0 : number(l, 5);
    double a = number(l, 6, kind == Ink::Image ? 1 : 0), b = number(l, 7);
    auto color = kind == Ink::Text ? luaL_checkstring(l, 5) : value;
    Ink cmd{kind, {x, y, w, h}, {}, {}, a, b};
    if (kind != Ink::Image)
        cmd.color = QColor::fromString(QString::fromUtf8(color, int(qMin<size_t>(strlen(color), 16))));
    if (kind == Ink::Image || kind == Ink::Text)
        cmd.value = QString::fromUtf8(value);
    if (kind == Ink::Image)
        cmd.a = qBound(0., a, 1.);
    if (kind == Ink::Text) {
        cmd.rect = QRectF(x - 1, y - 1, 2, 2);
        cmd.a = qBound(1., w, 256.);
        cmd.b = a;
    }
    f->output->ink.append(std::move(cmd));
    return 0;
}
int get(lua_State* l) {
    auto key = luaL_checkstring(l, 1);
    auto* f = context(l);
    lua_pushnumber(l, f ? f->s.vars.value(QString::fromUtf8(key)) : 0);
    return 1;
}
int set(lua_State* l) {
    auto key = luaL_checkstring(l, 1);
    double value = luaL_checknumber(l, 2);
    auto* f = context(l);
    if (f && std::isfinite(value) && strlen(key) <= 128 && f->s.vars.size() < 512)
        f->s.vars[QString::fromUtf8(key)] = value;
    return 0;
}
int gameplay(lua_State* l) {
    auto* f = context(l);
    if (!f)
        return luaL_error(l, "Game calls require an event");
    auto op = int(lua_tointeger(l, lua_upvalueindex(1)));
    const char* key = op < 6 ? luaL_checkstring(l, 1) : "";
    double value = luaL_optnumber(l, op < 6 ? 2 : 1, 0);
    if (!std::isfinite(value) || strlen(key) > 128)
        return luaL_error(l, "Invalid Game argument");
    if ((op == 6 || op == 7) && (value < 0 || value > 9 || std::trunc(value) != value))
        return luaL_error(l, "Expected slot 0..9");
    auto& g = f->game;
    switch (op) {
    case 0:
        g.adjust(key, value);
        break;
    case 1:
        value = g.items.value(key);
        break;
    case 2:
        g.quest(key, int(qBound(0., value, 65535.)));
        break;
    case 3:
        value = g.quests.value(key);
        break;
    case 4:
        g.writeValue(key, value);
        break;
    case 5:
        value = g.values.value(key);
        break;
    case 6:
        g.saveRequest = int(value);
        break;
    case 7:
        g.loadRequest = int(value);
        break;
    case 8:
        g.damage(value);
        break;
    case 9:
        value = g.health;
        break;
    case 10:
        g.currency = qBound(0., g.currency + value, 1e12);
        value = g.currency;
        break;
    case 11:
        g.experience = qBound(0., g.experience + value, 1e12);
        value = g.experience;
        break;
    }
    lua_pushnumber(l, value);
    return 1;
}
} // namespace
void Script::check(int status) {
    if (status != LUA_OK)
        throw std::runtime_error((file + ": " + QString::fromUtf8(lua_tostring(L, -1))).toStdString());
}
Script::Script(QString path) : file(path) {
    auto code = read(path);
    L = lua_newstate(allocate, &memory);
    require(L, "Lua allocation failed");
    try {
        *static_cast<Frame**>(lua_getextraspace(L)) = nullptr;
        luaL_requiref(L, "_G", luaopen_base, 1);
        lua_pop(L, 1);
        luaL_requiref(L, "math", luaopen_math, 1);
        lua_pop(L, 1);
        luaL_requiref(L, "table", luaopen_table, 1);
        lua_pop(L, 1);
        for (auto key : {"load", "loadfile", "dofile", "pcall", "xpcall", "collectgarbage", "getmetatable",
                         "print", "warn"}) {
            lua_pushnil(L);
            lua_setglobal(L, key);
        }
        lua_newtable(L);
        lua_pushcfunction(L, held);
        lua_setfield(L, -2, "is_pressed");
        lua_pushcfunction(L, tapped);
        lua_setfield(L, -2, "tapped");
        lua_setglobal(L, "Input");
        lua_newtable(L);
        int shape = 0;
        for (auto key : {"box", "oval", "image", "text", "strip"}) {
            lua_pushinteger(L, shape++);
            lua_pushcclosure(L, draw, 1);
            lua_setfield(L, -2, key);
        }
        lua_setglobal(L, "Draw");
        lua_newtable(L);
        lua_pushcfunction(L, get);
        lua_setfield(L, -2, "get");
        lua_pushcfunction(L, set);
        lua_setfield(L, -2, "set");
        lua_setglobal(L, "Flow");
        lua_newtable(L);
        int op = 0;
        for (auto key : {"add_item", "count", "set_quest", "quest", "set", "get", "save", "load", "damage",
                         "health", "currency", "xp"}) {
            lua_pushinteger(L, op++);
            lua_pushcclosure(L, gameplay, 1);
            lua_setfield(L, -2, key);
        }
        lua_pushcfunction(L, exists);
        lua_setfield(L, -2, "exists");
        lua_pushcfunction(L, cue);
        lua_setfield(L, -2, "sound");
        lua_pushcfunction(L, mute);
        lua_setfield(L, -2, "mute");
        lua_setglobal(L, "Game");
        check(luaL_loadstring(L, bootstrap));
        check(lua_pcall(L, 0, 1, 0));
        check(luaL_loadbufferx(L, code.data(), code.size(), ("@" + path).toUtf8(), "t"));
        lua_sethook(L, limit, LUA_MASKCOUNT, 100000);
        check(lua_pcall(L, 0, 0, 0));
    } catch (...) {
        lua_close(L);
        throw;
    }
}
Script::~Script() {
    lua_close(L);
}
void Script::run(QString event, Frame& f) {
    *static_cast<Frame**>(lua_getextraspace(L)) = &f;
    lua_pushvalue(L, 1);
    lua_pushstring(L, event.toUtf8());
    for (auto value : {f.e.x, f.e.y, f.s.vx, f.s.vy})
        lua_pushnumber(L, value);
    lua_pushboolean(L, f.s.grounded);
    lua_pushstring(L, f.other.toUtf8());
    lua_pushnumber(L, Frame::dt);
    lua_pushnumber(L, f.score);
    lua_pushnumber(L, f.e.angle);
    lua_sethook(L, limit, LUA_MASKCOUNT, 100000);
    auto result = lua_pcall(L, 10, 9, 0);
    *static_cast<Frame**>(lua_getextraspace(L)) = nullptr;
    check(result);
    int index = 2;
    for (auto ptr : {&f.e.x, &f.e.y, &f.s.vx, &f.s.vy, &f.score, &f.e.angle}) {
        require(lua_isnumber(L, index) && std::isfinite(lua_tonumber(L, index)),
                file + ": expected finite number");
        *ptr = lua_tonumber(L, index++);
    }
    f.s.play |= lua_toboolean(L, 8);
    f.s.emitBurst |= lua_toboolean(L, 9);
    f.s.dead |= lua_toboolean(L, 10);
    lua_settop(L, 1);
}
} // namespace de
