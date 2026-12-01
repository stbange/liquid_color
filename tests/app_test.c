#include "studio.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define REQUIRE(x) do{if(!(x)){fprintf(stderr,"%s:%d: %s (%s)\n",__FILE__,__LINE__,#x,a->status);return 1;}}while(0)
static void draw(Studio *a){lc_ui(a);lc_render_frame(a);}
static void batch(Studio *a,SDL_Event *e,int count){
    for(int i=0;i<count;i++)SDL_PushEvent(e+i);
    nk_input_begin(&a->nk);SDL_Event item;while(SDL_PollEvent(&item))lc_event(a,&item);nk_input_end(&a->nk);draw(a);
}
static SDL_Event mouse(int kind,float x,float y){
    SDL_Event e={0};e.type=(SDL_EventType)kind;
    if(kind==SDL_EVENT_MOUSE_MOTION){e.motion.x=x;e.motion.y=y;}else{e.button.x=x;e.button.y=y;e.button.button=SDL_BUTTON_LEFT;}
    return e;
}
static void tap(Studio *a,float x,float y){
    SDL_Event down=mouse(SDL_EVENT_MOUSE_BUTTON_DOWN,x,y),up=mouse(SDL_EVENT_MOUSE_BUTTON_UP,x,y);
    batch(a,&down,1);batch(a,&up,1);batch(a,NULL,0);
}
static bool click(Studio *a,const char *label){
    for(int i=0;i<a->control_count;i++)if(!strcmp(a->controls[i].label,label)){
        struct nk_rect r=a->controls[i].rect;tap(a,r.x+r.w/2,r.y+r.h/2);return true;
    }
    fprintf(stderr,"Missing control: %s\n",label);return false;
}
static SDL_Event finger(int kind,int id,float x,float y){
    SDL_Event e={0};e.type=(SDL_EventType)kind;e.tfinger.fingerID=id;e.tfinger.touchID=5;e.tfinger.x=x;e.tfinger.y=y;return e;
}
static void cleanup(Studio *a){
    const char *names[]={"current.lcw","active.lua","personal.lcpreset","clean.png","scene.png","transfer.lcw","bad","local.lua","copy.lcpreset"};
    char buf[1280];for(int i=0;i<9;i++){snprintf(buf,sizeof buf,"%s%s",a->user,names[i]);remove(buf);}
}
static int game(Studio *a){
    batch(a,NULL,0);REQUIRE(!a->advanced&&!a->sheet.paused);
    REQUIRE(click(a,"Stub 1.1")&&a->sheet.settings.v[LC_TIP]==1.1);
    Box p=a->paper;float x=p.x+p.w*.3f,y=p.y+p.h*.3f;
    SDL_Event stroke[]={mouse(SDL_EVENT_MOUSE_BUTTON_DOWN,x,y),mouse(SDL_EVENT_MOUSE_MOTION,x+75,y+7),mouse(SDL_EVENT_MOUSE_BUTTON_UP,x+75,y+7)};
    batch(a,stroke,3);REQUIRE(a->history.nu==1&&lc_smudge_mass(&a->sheet)>0);
    REQUIRE(click(a,"Undo")&&lc_smudge_mass(&a->sheet)==0);REQUIRE(click(a,"Redo")&&lc_smudge_mass(&a->sheet)>0);
    REQUIRE(click(a,"Advanced settings  +")&&a->advanced);
    REQUIRE(click(a,"Room & light"));REQUIRE(a->group==LC_ROOM);
    REQUIRE(lc_edit(a,LC_LAMP,80));REQUIRE(lc_action(a,"cap"));
    tap(a,x,y);REQUIRE(fabs(a->sheet.settings.v[LC_CAP_X]-30)<1);lc_action(a,"cap");
    REQUIRE(click(a,"File"));REQUIRE(click(a,"Pause drying")&&a->sheet.paused);
    uint64_t saved_tick=a->sheet.tick;REQUIRE(lc_action(a,"save"));lc_action(a,"advance");REQUIRE(lc_action(a,"reopen")&&saved_tick==a->sheet.tick);
    REQUIRE(lc_edit(a,LC_FEED,.005));lc_mark(&a->sheet,20,20,.8,0,3,200);REQUIRE(a->sheet.ledger.feed<.001);
    REQUIRE(click(a,"Refill")&&a->sheet.ledger.feed>.1);
    char path[1280];snprintf(path,sizeof path,"%sclean.png",a->user);REQUIRE(lc_file_save(a,LC_ART,path));SDL_Surface *art=SDL_LoadPNG(path);
    snprintf(path,sizeof path,"%sscene.png",a->user);REQUIRE(lc_file_save(a,LC_SCENE,path));SDL_Surface *scene=SDL_LoadPNG(path);
    REQUIRE(art&&scene&&art->w==a->output&&scene->w==art->w);
    Uint8 ar,ag,ab,aa,sr,sg,sb,sa;SDL_ReadSurfacePixel(art,2,2,&ar,&ag,&ab,&aa);SDL_ReadSurfacePixel(scene,2,2,&sr,&sg,&sb,&sa);
    REQUIRE(ar>sr+30);SDL_DestroySurface(art);SDL_DestroySurface(scene);
    LcBytes before={0},after={0};lc_encode(&a->sheet,&before);
    SDL_Event nav[]={finger(SDL_EVENT_FINGER_DOWN,101,.28,.40),finger(SDL_EVENT_FINGER_DOWN,102,.46,.4),finger(SDL_EVENT_FINGER_MOTION,102,.61,.4),finger(SDL_EVENT_FINGER_UP,101,.28,.40),finger(SDL_EVENT_FINGER_UP,102,.61,.40)};
    batch(a,nav,5);lc_encode(&a->sheet,&after);REQUIRE(a->zoom>1&&before.size==after.size&&!memcmp(before.data,after.data,before.size));
    lc_free_bytes(&before);lc_free_bytes(&after);puts("Native writing session passed, including wet state, shadow placement, pinch rollback and PNGs.");return 0;
}
static int components(Studio *a){
    batch(a,NULL,0);a->output=320;char p[1280],source[1280];snprintf(p,sizeof p,"%sbad",a->user);
    REQUIRE(!lc_file_load(a,LC_PROJECT,p));REQUIRE(lc_save_file(p,"invalid",7));
    REQUIRE(!lc_file_load(a,LC_PROJECT,p)&&!lc_file_load(a,LC_PRESET,p)&&!lc_file_load(a,LC_PACK,p));
    REQUIRE(!lc_file_save(a,LC_PACK,p));lc_file_result(a,LC_PROJECT,NULL,false);
    REQUIRE(!lc_edit(a,LC_TIP,999));REQUIRE(lc_edit(a,LC_CONCENTRATION,30));lc_select(a,LC_INK,1);lc_select(a,LC_PAPER,1);
    REQUIRE(lc_action(a,"reset")&&lc_action(a,"pause")&&lc_action(a,"pause"));REQUIRE(!lc_action(a,"unknown")&&!lc_action(a,"undo"));
    REQUIRE(lc_action(a,"compare")&&lc_action(a,"undo")&&lc_action(a,"redo"));
    a->preset_name[0]=0;REQUIRE(!lc_action(a,"copy"));strcpy(a->preset_name,"Personal stub");
    REQUIRE(lc_action(a,"copy")&&lc_action(a,"personal"));REQUIRE(lc_action(a,"save")&&lc_action(a,"reopen"));
    snprintf(p,sizeof p,"%scopy.lcpreset",a->user);lc_file_result(a,LC_PRESET,p,true);lc_file_result(a,LC_PRESET,p,false);
    snprintf(p,sizeof p,"%stransfer.lcw",a->user);REQUIRE(lc_file_save(a,LC_PROJECT,p));
    snprintf(source,sizeof source,"%sscripts/studio.lua",a->root);LcBytes raw={0};REQUIRE(lc_read_file(source,256*1024,&raw));
    REQUIRE(!lc_file_load(a,LC_PACK,source));char *id=strstr((char*)raw.data,"\"studio\"");REQUIRE(id);memcpy(id+1,"custom",6);
    char local[1280];snprintf(local,sizeof local,"%slocal.lua",a->user);REQUIRE(lc_save_file(local,raw.data,raw.size));lc_free_bytes(&raw);
    REQUIRE(lc_file_load(a,LC_PACK,local));REQUIRE(lc_file_load(a,LC_PROJECT,p));REQUIRE(!strcmp(a->pack->id,"studio"));
    Studio fresh={0};REQUIRE(lc_studio_init(&fresh,a->root,a->user,1024));lc_studio_close(&fresh);
    LcSheet other={0};REQUIRE(lc_init(&other,24,16,24));strcpy(other.settings.pack,"absent");LcBytes encoded={0};lc_encode(&other,&encoded);
    REQUIRE(lc_save_file(p,encoded.data,encoded.size));REQUIRE(!lc_file_load(a,LC_PROJECT,p));lc_free_bytes(&encoded);lc_destroy(&other);
    REQUIRE(!lc_studio_init(&fresh,"missing-contents/",a->user,1024));lc_studio_close(&fresh);
    a->mobile=false;lc_layout(a,1160,1100);a->advanced=true;
    for(int g=0;g<4;g++){a->group=g;a->param=-1;lc_action(a,"reset");draw(a);REQUIRE(click(a,">"));REQUIRE(click(a,"<"));}
    a->group=LC_ROOM;a->param=LC_TEMP;lc_edit(a,LC_TEMP,25);draw(a);REQUIRE(click(a,"Apply   C"));REQUIRE(click(a,"Reset group"));
    a->group=0;draw(a);REQUIRE(click(a,"Compare strokes"));REQUIRE(click(a,"Save copy"));REQUIRE(click(a,"Load copy"));
    a->group=LC_ROOM;draw(a);REQUIRE(click(a,"Move pen cap"));lc_action(a,"cap");
    a->mobile=false;a->advanced=false;a->menu=false;lc_layout(a,420,780);draw(a);REQUIRE(click(a,"Tools"));REQUIRE(a->drawer);REQUIRE(click(a,"Close"));
    REQUIRE(click(a,"File"));REQUIRE(click(a,"Fit sheet"));REQUIRE(!a->menu);
    lc_layout(a,1160,780);float x=a->paper.x+a->paper.w*.3f,y=a->paper.y+a->paper.h*.4f;
    SDL_Event e=mouse(SDL_EVENT_MOUSE_BUTTON_DOWN,x,y);e.button.which=SDL_PEN_MOUSEID;batch(a,&e,1);REQUIRE(!a->dragging);
    SDL_Event pen[10]={0};pen[0].type=SDL_EVENT_PEN_PROXIMITY_IN;pen[1].type=SDL_EVENT_PEN_AXIS;pen[1].paxis.axis=SDL_PEN_AXIS_PRESSURE;pen[1].paxis.value=.7f;
    pen[2]=pen[1];pen[2].paxis.axis=SDL_PEN_AXIS_XTILT;pen[2].paxis.value=24;pen[3]=pen[2];pen[3].paxis.axis=SDL_PEN_AXIS_YTILT;
    pen[4].type=SDL_EVENT_PEN_DOWN;pen[4].ptouch.x=x;pen[4].ptouch.y=y;pen[5]=finger(SDL_EVENT_FINGER_DOWN,7,.3,.3);
    pen[6].type=SDL_EVENT_PEN_MOTION;pen[6].pmotion.x=x+25;pen[6].pmotion.y=y+3;
    pen[7].type=SDL_EVENT_PEN_UP;pen[7].ptouch.x=x+25;pen[7].ptouch.y=y+3;pen[8].type=SDL_EVENT_PEN_PROXIMITY_OUT;batch(a,pen,9);
    REQUIRE(!a->active_contacts&&!a->pen_down&&a->history.nu>0);
    SDL_Event touches[]={finger(SDL_EVENT_FINGER_DOWN,51,.24,.4),finger(SDL_EVENT_FINGER_MOTION,51,.26,.4),finger(SDL_EVENT_FINGER_CANCELED,51,.26,.4)};
    batch(a,touches,3);REQUIRE(!a->dragging);touches[0].tfinger.touchID=SDL_PEN_TOUCHID;batch(a,touches,1);REQUIRE(!a->dragging);
    SDL_Event nav[]={finger(SDL_EVENT_FINGER_DOWN,8,.2,.4),finger(SDL_EVENT_FINGER_DOWN,9,.4,.4),finger(SDL_EVENT_FINGER_MOTION,9,.6,.4),finger(SDL_EVENT_FINGER_UP,8,.2,.4),finger(SDL_EVENT_FINGER_UP,9,.6,.4)};
    batch(a,nav,5);REQUIRE(a->zoom>1);lc_action(a,"fit");
    e=mouse(SDL_EVENT_MOUSE_BUTTON_DOWN,x,y);batch(a,&e,1);a->last_stamp=0;lc_advance(a,.2);e.type=SDL_EVENT_WINDOW_FOCUS_LOST;batch(a,&e,1);
    e=(SDL_Event){0};e.type=SDL_EVENT_MOUSE_WHEEL;e.wheel.mouse_x=x;e.wheel.mouse_y=y;e.wheel.y=1;batch(a,&e,1);
    e.wheel.mouse_x=1157;batch(a,&e,1);
    e.type=SDL_EVENT_KEY_DOWN;e.key.key=SDLK_S;e.key.mod=SDL_KMOD_CTRL;batch(a,&e,1);
    e.key.key=SDLK_Z;batch(a,&e,1);e.key.key=SDLK_Y;batch(a,&e,1);e.key.key=SDLK_ESCAPE;batch(a,&e,1);
    e.key.key=SDLK_LEFT;batch(a,&e,1);e.type=SDL_EVENT_KEY_UP;batch(a,&e,1);
    e.type=SDL_EVENT_TEXT_INPUT;e.text.text="0.5";batch(a,&e,1);
    e=(SDL_Event){0};e.type=SDL_EVENT_USER;e.user.code=LC_PROJECT+8;e.user.data1=SDL_strdup(p);batch(a,&e,1);
    char out[1280];snprintf(out,sizeof out,"%sclean.png",a->user);REQUIRE(lc_file_save(a,LC_ART,out)&&lc_file_save(a,LC_SCENE,out));
    e.type=SDL_EVENT_QUIT;batch(a,&e,1);REQUIRE(a->quit);puts("Application components passed.");return 0;
}
static int cmp(const void *p,const void *q){double a=*(const double*)p,b=*(const double*)q;return (a>b)-(a<b);}
static int benchmark(Studio *a){
    double ms[120];lc_action(a,"compare");
    for(int i=0;i<125;i++){Uint64 t=SDL_GetPerformanceCounter();lc_advance(a,1./60);draw(a);
        if(i>=5)ms[i-5]=(SDL_GetPerformanceCounter()-t)*1000./SDL_GetPerformanceFrequency();}
    qsort(ms,120,sizeof *ms,cmp);
    printf("output=%d grid=%dx%d viewport=%dx%d p50=%.3f ms p95=%.3f ms p99=%.3f ms\n",a->output,a->sheet.w,a->sheet.h,a->w,a->h,ms[60],ms[114],ms[118]);return 0;
}
int lc_app_test(Studio *a,const char *mode){
    cleanup(a);lc_history_clear(&a->history);
    lc_destroy(&a->sheet);lc_init(&a->sheet,768,512,148);
    int rc=!strcmp(mode,"benchmark")?benchmark(a):!strcmp(mode,"replay")?game(a):components(a);
    cleanup(a);return rc;
}
