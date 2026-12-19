#include "behavior.h"
namespace de {
QMap<QString,NodeType>& library(){
    static auto types=[]{
        QMap<QString,NodeType> t;
        for(QString op:{"Create","Update","TriggerEnter","TriggerExit","CollisionEnter","CollisionExit","Click"})
            t[op]={"Event","Exec","","","",[](Frame&,double,double,QString){return 0.;}};
#define NODE(op,cat,out,aType,bType,field,expr) t[op]={cat,out,aType,bType,field,[](Frame& f,double a,double b,QString key)->double{return (expr);}};
#define MATH(op,expr) NODE(op,"Math","Number","Number","Number","",expr)
#define EFFECT(op,expr) NODE(op,"Action","Exec","Number","","",expr)
        MATH("Add",a+b) MATH("Subtract",a-b) MATH("Multiply",a*b) MATH("Min",qMin(a,b)) MATH("Max",qMax(a,b))
        MATH("Divide",b==0?throw std::runtime_error("Division by zero"):a/b)
        MATH("Modulo",b==0?throw std::runtime_error("Modulo by zero"):std::fmod(a,b))
        MATH("Power",std::pow(a,b))
        NODE("Absolute","Math","Number","Number","","",std::abs(a))
        NODE("Less","Logic","Bool","Number","Number","",a<b)
        NODE("Greater","Logic","Bool","Number","Number","",a>b)
        NODE("Equal","Logic","Bool","Number","Number","",a==b)
        NODE("And","Logic","Bool","Bool","Bool","",a&&b)
        NODE("Or","Logic","Bool","Bool","Bool","",a||b)
        NODE("Not","Logic","Bool","Bool","","",!a)
        NODE("Branch","Logic","Exec","Bool","","",a)
        NODE("Held","Input","Bool","","","Key",f.held.contains(key.toUpper()))
        NODE("Pressed","Input","Bool","","","Key",f.pressed.contains(key.toUpper()))
        NODE("Axis","Input","Number","","","Negative,Positive",int(f.held.contains(key.section(',',1,1).trimmed().toUpper()))-int(f.held.contains(key.section(',',0,0).trimmed().toUpper())))
        NODE("Grounded","Physics","Bool","","","",f.s.grounded)
        NODE("Other tag","Physics","Bool","","","Tag",f.other==key)
        NODE("Velocity X","Physics","Number","","","",f.s.vx)
        NODE("Velocity Y","Physics","Number","","","",f.s.vy)
        NODE("Position X","Transform","Number","","","",f.e.x)
        NODE("Position Y","Transform","Number","","","",f.e.y)
        NODE("Delta time","Time","Number","","","",Frame::dt)
        NODE("Get score","Data","Number","","","",f.score)
        NODE("Read","Data","Number","","","Variable",f.s.vars.value(key))
        NODE("Write","Data","Exec","Number","","Variable",f.s.vars[key]=a)
        NODE("Log","Debug","Exec","Number","","Label",(f.log.append(key+": "+QString::number(a)),0))
        NODE("Translate","Transform","Exec","Number","Number","",(f.e.x+=a,f.e.y+=b))
        NODE("Position","Transform","Exec","Number","Number","",(f.e.x=a,f.e.y=b))
        NODE("Set text","UI","Exec","","","Text",(f.e.text=key,0))
        NODE("Hide","Action","Exec","","","",f.e.visible=false)
        NODE("Show","Action","Exec","","","",f.e.visible=true)
        NODE("Burst","Effects","Exec","","","",f.s.emitBurst=true)
        NODE("Play sound","Audio","Exec","","","",f.s.play=true)
        NODE("Stop sound","Audio","Exec","","","",f.s.stop=true)
        NODE("Destroy","Action","Exec","","","",f.s.dead=true)
        EFFECT("Set velocity X",f.s.vx=a) EFFECT("Set velocity Y",f.s.vy=a)
        EFFECT("Add score",f.score+=a) EFFECT("Rotate",f.e.angle+=a)
        EFFECT("Opacity",f.e.opacity=std::clamp(a,0.,1.))
        EFFECT("Animation speed",f.e.fps=std::clamp(a,0.,240.))
#undef EFFECT
#undef MATH
#undef NODE
        return t;
    }();
    return types;
}
Graph Graph::load(Json obj){
    Graph g;require(obj["nodes"].isArray(),"Invalid graph");
    for(auto item:obj["nodes"].toArray()){
        auto o=item.toObject();
        g.nodes.append(Node{o["op"].toString(),o["param"].toString(),{o["x"].toDouble(),o["y"].toDouble()},
            o["next"].toInt(-1),o["alt"].toInt(-1),o["a"].toInt(-1),o["b"].toInt(-1),o["va"].toDouble(),o["vb"].toDouble(),o["break"].toBool()});
    }
    g.validate();return g;
}
Json Graph::json()const{
    QJsonArray items;for(auto& n:nodes)items.append(Json{{"op",n.op},{"param",n.param},{"x",n.pos.x()},{"y",n.pos.y()},
        {"next",n.next},{"alt",n.alt},{"a",n.a},{"b",n.b},{"va",n.va},{"vb",n.vb},{"break",n.breakpoint}});
    return {{"format",1},{"nodes",items}};
}
void Graph::validate()const{
    require(nodes.size()<=1024,"Maximum 1024 nodes");QList<int> color(nodes.size(),0);
    const auto& types=library();
    std::function<void(int,int)> visit=[&](int i,int depth){
        require(depth<128&&color[i]!=1,"Flow cycle or excessive depth at "+QString::number(i));
        if(color[i]==2)return;color[i]=1;
        auto& n=nodes[i];require(types.contains(n.op),"Unknown node "+n.op);auto t=types[n.op];
        auto check=[&](int index,QString type){
            if(index==-1)return;require(index>=0&&index<nodes.size(),"Dangling edge");
            auto dst=types.value(nodes[index].op);
            require(!type.isEmpty()&&dst.output==type&&!dst.event(),"Invalid "+type+" connection at "+n.op);visit(index,depth+1);
        };
        check(n.next,t.exec()?"Exec":""); check(n.alt,n.op=="Branch"?"Exec":"");check(n.a,t.a);check(n.b,t.b);
        require((t.a!="Bool"||n.va==0||n.va==1)&&(t.b!="Bool"||n.vb==0||n.vb==1),"Boolean must be 0 or 1");
        color[i]=2;
    };
    for(int i=0;i<nodes.size();++i)visit(i,0);
}
void Graph::run(QString event,Frame& f,QList<int>& trace,bool& hit)const{
    int budget=4096;const auto& types=library();
    std::function<double(int,int)> eval=[&](int i,int depth)->double{
        require(--budget>=0&&depth<128,"Flow instruction limit");
        auto& n=nodes[i];auto& t=types.constFind(n.op).value();
        auto a=n.a<0?n.va:eval(n.a,depth+1);auto b=n.b<0?n.vb:eval(n.b,depth+1);
        trace.append(i);if(trace.size()>64)trace.removeFirst();hit|=n.breakpoint;
        double r=t.run(f,a,b,n.param);require(std::isfinite(r),"Invalid result: "+n.op);return r;
    };
    for(int i=0;i<nodes.size();++i)if(nodes[i].op==event){
        for(int j=i;j>=0;){
            auto result=eval(j,0);auto& n=nodes[j];j=n.op=="Branch"&&!result?n.alt:n.next;
        }
    }
}
}
