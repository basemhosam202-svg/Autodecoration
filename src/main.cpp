#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/general.hpp>
#include <algorithm>
#include <cmath>
#include <random>
#include <set>
#include <string>
#include <vector>

using namespace geode::prelude;

// Theme Decorator — enhanced procedural scenery generator.
// Uses Geometry Dash editor objects for block, spike, slope and square details.
// All generated scenery objects are marked NoTouch so they do not alter gameplay.

struct Theme {
    const char* name;
    ccColor3B bg, main, accent, detail;
    float baseY, spread, scale, density, movement;
    int motif;
};

static const Theme THEMES[8] = {
    {"Electro",    {8,10,34},    {0,220,255},   {255,235,55},  {70,80,180},    145,90,1.15f,1.10f,34,0},
    {"Void",       {2,0,12},     {105,35,175},  {220,190,255},{35,12,65},     125,115,1.45f,.95f,58,1},
    {"Valentine",  {55,5,30},    {245,65,135},  {255,205,225},{125,25,75},    135,65,.95f,.90f,22,2},
    {"Underwater", {0,24,62},    {0,145,190},   {115,245,220},{10,70,125},    105,85,.90f,.82f,30,3},
    {"Modern",     {22,24,31},   {205,215,225}, {255,125,45}, {90,105,125},   150,45,1.20f,.86f,18,4},
    {"Sky High",   {65,145,220}, {235,248,255}, {255,220,125},{125,195,245},  225,75,1.30f,.92f,16,5},
    {"Earthly",    {35,65,50},   {95,155,75},   {205,155,90}, {45,105,65},    100,70,1.10f,.88f,12,6},
    {"Hell",       {28,0,0},     {220,35,8},    {255,165,20}, {95,8,12},      120,100,1.20f,1.08f,48,7},
};

struct Piece {
    float x, y, scale, rot;
    bool accent;
    int group;
};

struct ScenePiece {
    int objectID;
    float x, y, scale, rotation;
    int channel, group, zLayer;
    bool flipX, flipY;
};

static float rnd(std::mt19937& rng, float lo, float hi) {
    return std::uniform_real_distribution<float>(lo, hi)(rng);
}

static std::vector<ScenePiece> makeScene(Theme const& t, float length, unsigned seed) {
    std::mt19937 rng(seed);
    std::vector<ScenePiece> out;
    auto add = [&](int id, float x, float y, float scale, float rotation,
                   int channel, int group, int z, bool fx=false, bool fy=false) {
        if (x >= -100.f && x <= length + 100.f)
            out.push_back({id,x,y,scale,rotation,channel,group,z,fx,fy});
    };

    // Distant square silhouettes establish depth behind the playfield.
    float backStep = 190.f / t.density;
    int col = 0;
    for (float x=-35.f; x<=length+35.f; x+=backStep,++col) {
        float y=185.f+rnd(rng,-t.spread*.55f,t.spread*.55f);
        float sz=t.scale*rnd(rng,1.45f,2.65f);
        float a=(t.motif==4 ? 0.f : 45.f)+rnd(rng,-12.f,12.f);
        add(211,x,y,sz,a,902,-1,-3);
        add(211,x+backStep*.42f,y+rnd(rng,-75.f,75.f),sz*.42f,a+45.f,903,-1,-3);
        if(col%2==0) add(211,x+backStep*.72f,315.f+rnd(rng,-35.f,35.f),sz*.28f,0,901,-1,-2);
    }

    // Repeating block-and-slope architecture.
    float step=112.f/t.density;
    int i=0;
    for(float x=-20.f;x<=length+20.f;x+=step,++i) {
        float y=t.baseY+sinf(x/230.f+t.motif)*t.spread*.24f+rnd(rng,-t.spread*.18f,t.spread*.18f);
        float sz=t.scale*rnd(rng,.82f,1.38f);
        add(1,x,y,sz,0,900,-1,-1);
        add(1,x+step*.28f,y+30.f*sz,sz*.58f,0,901,-1,-1);
        if(i%2==0) add(39,x+step*.58f,y+8.f,sz*.88f,0,900,-1,-1,i%4==0,i%4==2);
        else add(39,x-step*.18f,y+5.f,sz*.62f,0,901,-1,-1,true,false);

        // Decorative spikes are scenery-only and explicitly NoTouch.
        if(i%(t.motif==1||t.motif==7?2:3)==0)
            add(8,x+step*.45f,y+48.f*sz,sz*rnd(rng,.65f,1.05f),i%2?0.f:180.f,901,-1,0);

        for(int k=0;k<2;++k)
            add(211,x+step*(.18f+.42f*k),y+rnd(rng,45.f,105.f),
                rnd(rng,.22f,.48f)*t.scale,rnd(rng,-18.f,18.f),901+k,-1,0);
    }

    // Fine foreground fragments, assigned to five independent movement groups.
    float detailStep=48.f/t.density;
    int d=0;
    for(float x=18.f;x<=length;x+=detailStep,++d) {
        if(d%2==0) add(211,x,24.f+rnd(rng,0.f,48.f),rnd(rng,.20f,.42f)*t.scale,
                       rnd(rng,0.f,90.f),901,d%5,1);
        if(d%5==0) add(211,x+12.f,350.f+rnd(rng,-18.f,18.f),.30f*t.scale,45,903,(d/5)%5,1);
    }

    // Each preset has its own recognizable composition.
    if(t.motif==0) { // Electro: energy pylons and alternating diagonals.
        for(float x=35;x<length;x+=300) {
            add(211,x,245,1.8f,45,901,-1,-1); add(8,x+32,290,1.05f,0,901,-1,0);
            add(211,x+58,215,.48f,0,903,1,1);
        }
    } else if(t.motif==1) { // Void: nested portal frames and descending shards.
        for(float x=90;x<length;x+=360) {
            for(int n=0;n<3;++n) add(211,x+n*18.f,205-n*18.f,2.5f-n*.42f,45,n==1?901:902,-1,-2);
            add(39,x+90,105,1.7f,0,901,-1,-1,true,false);
            add(8,x+125,160,1.15f,180,901,-1,0);
        }
    } else if(t.motif==2) { // Valentine: paired diamonds and soft symmetry.
        for(float x=100;x<length;x+=320) {
            add(211,x,230,1.65f,45,901,-1,-1); add(211,x+35,230,1.65f,45,901,-1,-1);
            add(8,x+18,280,.9f,0,901,-1,0);
        }
    } else if(t.motif==3) { // Underwater: flowing ridges and bubble-like squares.
        for(float x=70;x<length;x+=260) {
            add(39,x,90,1.7f,0,900,-1,-1,true,false);
            add(39,x+45,90,1.7f,0,900,-1,-1,false,false);
            add(211,x+20,280,.55f,45,903,2,1);
        }
    } else if(t.motif==4) { // Modern: clean frames and stepped geometry.
        for(float x=80;x<length;x+=340) {
            add(1,x,220,1.9f,0,900,-1,-1); add(1,x+58,220,1.9f,0,900,-1,-1);
            add(39,x+116,190,1.4f,0,901,-1,-1,true,false);
        }
    } else if(t.motif==5) { // Sky High: floating square cloud formations.
        for(float x=60;x<length;x+=290) {
            add(211,x,315,1.8f,0,902,-1,-2); add(211,x+42,325,1.45f,0,902,-1,-2);
            add(211,x+78,310,1.15f,0,902,-1,-2); add(39,x+45,250,1.25f,0,901,-1,-1,true,false);
        }
    } else if(t.motif==6) { // Earthly: terraces, roots and stepped silhouettes.
        for(float x=45;x<length;x+=280) {
            add(1,x,82,1.9f,0,900,-1,-1); add(1,x+42,108,1.35f,0,900,-1,-1);
            add(39,x+85,125,1.25f,0,901,-1,-1,true,false); add(211,x+48,185,.75f,45,901,4,1);
        }
    } else { // Hell: broken towers, upward spikes and ember fragments.
        for(float x=40;x<length;x+=245) {
            add(1,x,100,2.f,0,900,-1,-1); add(8,x+15,170,1.25f,0,901,-1,0);
            add(39,x+55,120,1.55f,0,900,-1,-1,true,false); add(211,x+80,255,.48f,45,901,3,1);
        }
    }
    return out;
}

static void fail(std::string const& msg) {
    Notification::create(msg, NotificationIcon::Error)->show();
}

static std::vector<Piece> readDesign(std::string const& text) {
    auto a=text.find('{'), b=text.rfind('}');
    if(a==std::string::npos||b==std::string::npos||b<a) return {};
    auto parsed=matjson::parse(text.substr(a,b-a+1));
    if(parsed.isErr()) return {};
    auto root=parsed.unwrap();
    auto num=[](matjson::Value const& v,char const* key,double lo,double hi) {
        auto n=v[key].asDouble();
        return static_cast<float>(std::clamp(n.unwrapOr(lo),lo,hi));
    };
    std::vector<Piece> result;
    auto arr=root["pieces"];
    if(!arr.isArray()) return {};
    for(auto const& v:arr) {
        if(result.size()>=40) break;
        if(!v.isObject()) continue;
        result.push_back({num(v,"x",0,600),num(v,"y",0,400),num(v,"s",.2,3),
                          num(v,"r",0,360),num(v,"c",0,1)>.5f,
                          static_cast<int>(num(v,"g",-1,4))});
    }
    return result;
}

class ThemePopup : public Popup {
protected:
    EditorUI* m_ui=nullptr;
    int m_selected=-1;
    std::vector<CCMenuItemSpriteExtra*> m_actions;
    std::vector<CCLabelBMFont*> m_labels;

    CCNode* preview(Theme const& t) {
        auto draw=CCDrawNode::create();
        draw->setContentSize({90,60});
        CCPoint bg[4]={{0,0},{90,0},{90,60},{0,60}};
        draw->drawPolygon(bg,4,ccc4FFromccc3B(t.bg),0,ccc4FFromccc3B(t.bg));
        auto square=[&](float x,float y,float half,float deg,ccColor3B c) {
            float a=CC_DEGREES_TO_RADIANS(deg),cs=cosf(a)*half,sn=sinf(a)*half;
            CCPoint p[4]={{x-cs+sn,y-sn-cs},{x+cs+sn,y+sn-cs},
                          {x+cs-sn,y+sn+cs},{x-cs-sn,y-sn+cs}};
            draw->drawPolygon(p,4,ccc4FFromccc3B(c),0,ccc4FFromccc3B(c));
        };
        for(auto const& p:makeScene(t,280,1)) {
            float x=5+p.x*.28f,y=std::clamp(5.f+p.y*.14f,4.f,56.f);
            if(x<87) square(x,y,std::max(1.2f,p.scale*2.1f),p.rotation,
                p.channel==902?t.detail:(p.channel==901||p.channel==903?t.accent:t.main));
        }
        return draw;
    }

    bool init(EditorUI* ui) {
        if(!Popup::init(430.f,280.f)) return false;
        m_ui=ui; setTitle("Theme Decorator");
        for(int i=0;i<8;++i) {
            auto card=CCNode::create(); card->setContentSize({90,78});
            auto art=preview(THEMES[i]); art->setPosition({0,18}); card->addChild(art);
            auto label=CCLabelBMFont::create(THEMES[i].name,"bigFont.fnt");
            label->setScale(.35f); label->setPosition({45,8}); card->addChild(label);
            m_labels.push_back(label);
            auto btn=CCMenuItemSpriteExtra::create(card,this,menu_selector(ThemePopup::onPick));
            btn->setTag(i); btn->setPosition({65.f+(i%4)*100.f,200.f-(i/4)*95.f});
            m_buttonMenu->addChild(btn);
        }
        auto add=[&](char const* title,float x,SEL_MenuHandler cb) {
            auto spr=ButtonSprite::create(title); spr->setScale(.7f);
            auto btn=CCMenuItemSpriteExtra::create(spr,this,cb);
            btn->setPosition({x,28}); btn->setVisible(false);
            m_buttonMenu->addChild(btn); m_actions.push_back(btn);
        };
        add("Generate",90,menu_selector(ThemePopup::onGenerate));
        add("Copy AI",215,menu_selector(ThemePopup::onCopy));
        add("Paste AI",340,menu_selector(ThemePopup::onPaste));
        return true;
    }

    void onPick(CCObject* sender) {
        m_selected=sender->getTag();
        for(int i=0;i<8;++i) m_labels[i]->setColor(i==m_selected?ccColor3B{0,255,150}:ccColor3B{255,255,255});
        for(auto btn:m_actions) if(!btn->isVisible()) {
            btn->setVisible(true); btn->setScale(0);
            btn->runAction(CCEaseElasticOut::create(CCScaleTo::create(.45f,1.f),.55f));
        }
    }

    void onGenerate(CCObject*) {
        if(m_selected<0) return;
        decorate(m_ui,THEMES[m_selected],{});
        onClose(nullptr);
    }

    void onCopy(CCObject*) {
        if(m_selected<0) return;
        auto prompt=fmt::format(
            "Design decoration for a Geometry Dash level with the theme '{}'. "
            "Use only squares. Make a 600 unit wide repeating segment. Reply only JSON: "
            "{{\"pieces\":[{{\"x\":0-600,\"y\":0-400,\"s\":0.2-3,\"r\":0-360,\"c\":0 or 1,\"g\":-1 to 4}}]}}. "
            "Use 25 to 40 pieces and include every group 0-4 at least once.",
            THEMES[m_selected].name);
        utils::clipboard::write(prompt);
        Notification::create("AI prompt copied",NotificationIcon::Success)->show();
    }

    void onPaste(CCObject*) {
        if(m_selected<0) return;
        auto custom=readDesign(utils::clipboard::read());
        if(custom.empty()) return fail("Copy the AI's complete JSON reply first");
        decorate(m_ui,THEMES[m_selected],custom);
        onClose(nullptr);
    }

    static void decorate(EditorUI* ui,Theme const& t,std::vector<Piece> const& custom) {
        auto editor=ui->m_editorLayer;
        float length=1500.f;
        std::set<int> used;
        for(auto obj:CCArrayExt<GameObject*>(editor->m_objects)) {
            length=std::max(length,obj->getPositionX()+300.f);
            if(obj->m_groups) for(int i=0;i<obj->m_groupCount;++i) used.insert((*obj->m_groups)[i]);
        }
        length=std::min(length,30000.f);
        std::vector<int> groups;
        for(int id=100;groups.size()<5&&id<9999;++id) if(!used.count(id)) groups.push_back(id);
        if(groups.size()<5) return fail("Could not find five free group IDs");

        std::string data;
        auto addColor=[&](int channel,ccColor3B c,float y) {
            data+=fmt::format("1,899,2,0,3,{:.1f},7,{},8,{},9,{},10,0,23,{};",
                              y,int(c.r),int(c.g),int(c.b),channel);
        };
        addColor(1000,t.bg,465); addColor(1001,{static_cast<GLubyte>(t.bg.r/2),
            static_cast<GLubyte>(t.bg.g/2),static_cast<GLubyte>(t.bg.b/2)},495);
        addColor(900,t.main,525); addColor(901,t.accent,555); addColor(902,t.detail,585);
        addColor(903,{static_cast<GLubyte>((int(t.main.r)+int(t.detail.r))/2),
            static_cast<GLubyte>((int(t.main.g)+int(t.detail.g))/2),
            static_cast<GLubyte>((int(t.main.b)+int(t.detail.b))/2)},615);

        auto append=[&](int id,float x,float y,float scale,float rot,int channel,int group,
                        int z,bool flipX,bool flipY) {
            // 121,1 is the editor's NoTouch property for decoration.
            data+=fmt::format("1,{},2,{:.1f},3,{:.1f},4,{},5,{},6,{:.1f},32,{:.2f},21,{},24,{},121,1",
                id,x,y,flipX?1:0,flipY?1:0,rot,scale,channel,z);
            if(group>=0&&group<5) data+=fmt::format(",57,{}",groups[group]);
            data+=";";
        };

        if(custom.empty()) {
            std::random_device rd;
            for(auto const& p:makeScene(t,length,rd()))
                append(p.objectID,p.x,p.y,p.scale,p.rotation,p.channel,p.group,p.zLayer,p.flipX,p.flipY);
        } else {
            for(float start=0;start<=length;start+=600.f) for(auto const& p:custom)
                append(211,start+p.x,p.y,p.scale,p.rot,p.accent?901:900,p.group,
                       p.group>=0?1:-1,false,false);
        }

        // Paired move triggers give the five accent groups a gentle drift.
        for(int g=0;g<5;++g) {
            float x=180.f+g*std::max(100.f,(length-600.f)/5.f);
            for(int side=0;side<2;++side)
                data+=fmt::format("1,901,2,{:.1f},3,{},28,0,29,{},10,1,30,1,85,2,51,{};",
                    x+side*260.f,600+g*24,side?-t.movement:t.movement,groups[g]);
        }

        editor->createObjectsFromString(data,false,false);
        Notification::create(fmt::format("{} scenery generated!",t.name),NotificationIcon::Success)->show();
    }

public:
    static ThemePopup* create(EditorUI* ui) {
        auto ret=new ThemePopup();
        if(ret->init(ui)) { ret->autorelease(); return ret; }
        delete ret; return nullptr;
    }
};

class $modify(DecoEditorUI,EditorUI) {
    bool init(LevelEditorLayer* editor) {
        if(!EditorUI::init(editor)) return false;
        if(auto menu=this->getChildByID("settings-menu")) {
            auto sprite=ButtonSprite::create("Deco"); sprite->setScale(.5f);
            auto btn=CCMenuItemSpriteExtra::create(sprite,this,menu_selector(DecoEditorUI::onDeco));
            btn->setID("deco-button"_spr); menu->addChild(btn); menu->updateLayout();
        }
        return true;
    }
    void onDeco(CCObject*) {
        if(auto popup=ThemePopup::create(this)) popup->show();
    }
};
