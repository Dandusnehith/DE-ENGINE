#include "behavior.h"
#include <lua.hpp>
namespace de {
namespace {
// One bounded state per entity. Do not expose filesystem, dynamic loaders,
// protected calls, coroutines or the debug library to gameplay scripts.
void* allocate(void* ctx,void* ptr,size_t before,size_t size){
    auto& used=*static_cast<size_t*>(ctx);
    if(!ptr)before=0;
    if(!size){used-=before;free(ptr);return nullptr;}
    if(size>8*1024*1024||used-before+size>8*1024*1024)return nullptr;
    void* p=realloc(ptr,size);if(p)used=used-before+size;return p;
}
void limit(lua_State* l,lua_Debug*){luaL_error(l,"Instruction limit (100000)");}
const char* bootstrap=R"lua(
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
Frame* context(lua_State* l){return *static_cast<Frame**>(lua_getextraspace(l));}
int held(lua_State* l){
    const char* key=luaL_checkstring(l,1);
    auto* f=context(l);lua_pushboolean(l,f&&f->held.contains(QString::fromUtf8(key).toUpper()));return 1;
}
int get(lua_State* l){
    auto key=luaL_checkstring(l,1);auto* f=context(l);
    lua_pushnumber(l,f?f->s.vars.value(QString::fromUtf8(key)):0);return 1;
}
int set(lua_State* l){
    auto key=luaL_checkstring(l,1);double value=luaL_checknumber(l,2);auto* f=context(l);
    if(f&&std::isfinite(value)&&strlen(key)<=128&&f->s.vars.size()<512)f->s.vars[QString::fromUtf8(key)]=value;
    return 0;
}
}
void Script::check(int status){
    if(status!=LUA_OK)throw std::runtime_error((file+": "+QString::fromUtf8(lua_tostring(L,-1))).toStdString());
}
Script::Script(QString path):file(path){
    auto code=read(path);L=lua_newstate(allocate,&memory);require(L,"Lua allocation failed");
    try{
        *static_cast<Frame**>(lua_getextraspace(L))=nullptr;
        luaL_requiref(L,"_G",luaopen_base,1);lua_pop(L,1);
        luaL_requiref(L,"math",luaopen_math,1);lua_pop(L,1);
        luaL_requiref(L,"table",luaopen_table,1);lua_pop(L,1);
        for(auto key:{"load","loadfile","dofile","pcall","xpcall","collectgarbage","getmetatable","print","warn"}){
            lua_pushnil(L);lua_setglobal(L,key);
        }
        lua_newtable(L);lua_pushcfunction(L,held);lua_setfield(L,-2,"is_pressed");lua_setglobal(L,"Input");
        lua_newtable(L);lua_pushcfunction(L,get);lua_setfield(L,-2,"get");lua_pushcfunction(L,set);lua_setfield(L,-2,"set");lua_setglobal(L,"Flow");
        check(luaL_loadstring(L,bootstrap));check(lua_pcall(L,0,1,0));
        check(luaL_loadbufferx(L,code.data(),code.size(),("@"+path).toUtf8(),"t"));
        lua_sethook(L,limit,LUA_MASKCOUNT,100000);check(lua_pcall(L,0,0,0));
    }catch(...){lua_close(L);throw;}
}
Script::~Script(){lua_close(L);}
void Script::run(QString event,Frame& f){
    *static_cast<Frame**>(lua_getextraspace(L))=&f;
    lua_pushvalue(L,1);lua_pushstring(L,event.toUtf8());
    for(auto value:{f.e.x,f.e.y,f.s.vx,f.s.vy})lua_pushnumber(L,value);
    lua_pushboolean(L,f.s.grounded);lua_pushstring(L,f.other.toUtf8());lua_pushnumber(L,Frame::dt);
    lua_pushnumber(L,f.score);lua_pushnumber(L,f.e.angle);
    lua_sethook(L,limit,LUA_MASKCOUNT,100000);auto result=lua_pcall(L,10,9,0);
    *static_cast<Frame**>(lua_getextraspace(L))=nullptr;check(result);
    int index=2;
    for(auto ptr:{&f.e.x,&f.e.y,&f.s.vx,&f.s.vy,&f.score,&f.e.angle}){
        require(lua_isnumber(L,index)&&std::isfinite(lua_tonumber(L,index)),file+": expected finite number");
        *ptr=lua_tonumber(L,index++);
    }
    f.s.play|=lua_toboolean(L,8);f.s.emitBurst|=lua_toboolean(L,9);f.s.dead|=lua_toboolean(L,10);
    lua_settop(L,1);
}
}
