in vec2 uv;
in vec4 tint;
out vec4 pixel;
uniform sampler2D image;
uniform sampler2D grain;
uniform sampler2D flakeMap;
uniform sampler2D filmMap;
uniform int mode;
uniform vec4 page;
uniform vec4 light;
uniform vec4 object;
uniform vec2 sheetMM;
uniform float tooth;
uniform vec4 groundColor;
float capsule(vec2 p){
    vec2 axis=vec2(0.94,0.342);
    return length(p-axis*clamp(dot(p,axis),-10.0,10.0))-1.9;
}
float filmHeight(vec2 p){
    vec4 relief=texture(filmMap,p);
    return (exp(relief.r*7.601402)+exp(relief.b*11.06665)-2.0)*0.001;
}
void main(){
    if(mode==3){pixel=tint;return;}
    if(mode==0){pixel=texture(image,uv)*tint;return;}
    vec2 q=(uv-page.xy)/page.zw;
    vec2 mm=q*sheetMM;
    float g=texture(grain,mm/9.0).r-0.5;
    bool onSheet=all(greaterThanEqual(q,vec2(0.0))) && all(lessThanEqual(q,vec2(1.0)));
    vec3 board=vec3(0.730,0.708,0.658)+(g*0.055+0.018*(1.0-uv.y));
    vec2 pos=mm-object.xy*sheetMM;
    vec2 l=light.xy; float elev=light.z;
    vec2 outside=max(max(-mm,mm-sheetMM),0.0);
    board*=1.0-0.19*exp(-length(outside)/1.2);
    vec3 result=board;
    if(onSheet){
        vec4 ink=texture(image,q);
        float textureLight=g*(0.012+0.05*tooth);
        vec3 paperColor=groundColor.rgb+textureLight;
        result=paperColor*ink.rgb;
        if(mode!=2){
            result*=clamp(0.91+0.09*light.w+0.035*dot(q-0.5,-l),0.65,1.15);
            result+=vec3(0.14,0.16,0.18)*ink.a*(0.4+0.6*max(0.0,l.y));
        }
        vec4 film=texture(filmMap,q);
        if(film.a>0.0){
            vec2 texel=1.0/vec2(textureSize(filmMap,0));
            vec2 dh=vec2(filmHeight(q+vec2(texel.x,0))-filmHeight(q-vec2(texel.x,0)),
                         filmHeight(q+vec2(0,texel.y))-filmHeight(q-vec2(0,texel.y)));
            vec3 normal=normalize(vec3(-dh/(2.0*texel*sheetMM),1));
            vec3 lamp=mode==2 ? normalize(vec3(-0.5,-0.5,0.707107)) : vec3(l*cos(elev),sin(elev));
            float relief=clamp(1.0+0.65*(dot(lamp,normal)-lamp.z),0.45,1.4);
            float spec=pow(max(0.0,dot(normal,normalize(lamp+vec3(0,0,1)))),mix(8.,42.,film.g));
            result=mix(result,result*relief+vec3(0.18)*film.g*spec*(mode==2?1.0:light.w),film.a);
        }
        vec4 flake=texture(flakeMap,q);
        if(flake.a>0.0){
            float azimuth=flake.r*6.2831853, tilt=flake.g*1.5707963;
            vec3 normal=vec3(cos(azimuth)*sin(tilt),sin(azimuth)*sin(tilt),cos(tilt));
            vec3 lamp=mode==2 ? normalize(vec3(-0.5,-0.5,0.707107))
                              : vec3(l*cos(elev),sin(elev));
            vec3 halfVector=normalize(lamp+vec3(0,0,1));
            float width=max(0.055,flake.b*1.0472);
            float highlight=exp(-(1.0-max(0.0,dot(halfVector,normal)))/(width*width));
            vec3 metal=vec3(0.96,0.74,0.30)*(0.24+0.76*highlight)*(mode==2?1.0:light.w);
            result=mix(result,metal,flake.a);
        }
    }
    if(mode!=2 && object.z>0.0){
        vec2 shadowPos=pos+l*object.z/max(0.2,tan(elev));
        float shadow=1.0-smoothstep(-1.0,2.4,capsule(shadowPos));
        result*=1.0-0.28*shadow;
        float cap=capsule(pos);
        float along=dot(pos,vec2(0.94,0.342));
        float crosswise=dot(pos,vec2(-0.342,0.94));
        vec3 body=mix(vec3(0.095,0.127,0.12),vec3(0.32,0.35,0.31),exp(-3.2*abs(crosswise+0.6)));
        if(abs(along-7.5)<0.48 || abs(along-9.0)<0.24)body=vec3(.69,.54,.31);
        result=mix(result,body,1.0-smoothstep(-0.12,0.12,cap));
    }
    pixel=vec4(result,1.0);
}
