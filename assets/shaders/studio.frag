in vec2 uv;
in vec4 tint;
out vec4 pixel;
uniform sampler2D image;
uniform sampler2D grain;
uniform int mode;
uniform vec4 page;
uniform vec4 light;
uniform vec4 object;
uniform vec2 sheetMM;
uniform float tooth;
float capsule(vec2 p){
    vec2 axis=vec2(0.94,0.342);
    return length(p-axis*clamp(dot(p,axis),-10.0,10.0))-1.9;
}
void main(){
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
        vec3 paperColor=vec3(0.977,0.963,0.920)+textureLight;
        result=paperColor*ink.rgb;
        if(mode!=2){
            result*=clamp(0.91+0.09*light.w+0.035*dot(q-0.5,-l),0.65,1.15);
            result+=vec3(0.14,0.16,0.18)*ink.a*(0.4+0.6*max(0.0,l.y));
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
