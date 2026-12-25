#version 330
uniform sampler2D texture0;
uniform int lite;
in vec3 p;
in vec4 col;
in vec2 uv;
out vec4 frag;
float grain(vec2 q){return texture(texture0,q/1536.).b-.5;}
float randomCell(vec2 q){return grain(floor(q)*vec2(35.,27.)+.5);}
float edge(vec2 q){
    vec2 a=abs(fract(q)-.5);
    return max(a.x,a.y);
}
float sunLight(vec3 world){
    vec2 st=(world.xz+world.y*vec2(.72,-.48)+48.)/96.;
    float depth=(world.y+.13)*16./255.;
    if(lite!=0)return step(texture(texture0,st).r,depth);
    vec2 d=vec2(.48,-.48)/1536.;
    vec4 z=vec4(texture(texture0,st+d.xx).r,texture(texture0,st+d.xy).r,
                texture(texture0,st+d.yy).r,texture(texture0,st+d.yx).r);
    return dot(smoothstep(z-.003,z+.003,vec4(depth)),vec4(.25));
}
void main(){
    vec3 n=normalize(cross(dFdx(p),dFdy(p)));
    int m=int(round(col.a*255.));
    vec3 c=col.rgb;
    vec2 q=abs(n.y)>.65?p.xz:vec2(abs(n.z)>.7?p.x:p.z,p.y);
    if(lite!=0 && m!=9){
        if(m==1 || m==3){
            vec2 st=q*(m==1?vec2(1.86,3.55):vec2(1.48,2.95));
            st.x+=mod(floor(st.y),2.)*.5;
            c*=1.-.19*smoothstep(.448,.497,edge(st))*(1.-smoothstep(.05,.4,fwidth(st.y)));
            if(m==1){
                float d=min(abs(distance(q,vec2(-21.5,-9))-2.45),abs(distance(q,vec2(21,-10))-2.55));
                if(d<.087)c=vec3(.98,.48,.12);
                c*=texture(texture0,(q+48.)/96.).g;
            }
        }else if(m==4 || m==8 || m==5){
            float ribs=m==4?fract(uv.y*19.):m==5?fract(uv.x*10.):fract(uv.y*3.);
            c*=.81+.24*uv.y-.18*step(.91,ribs);
            if(edge(uv)>.451 || abs(uv.x-.5)<.018)c*=1.24;
        }else if(m==7)c*=1.-.28*step(.958,fract(q.x*4.));
        float sun=max(0.,dot(n,vec3(-.545,.757,.363)))*sunLight(p);
        c*=vec3(.717,.76,.827)+.056*n.y+sun*vec3(.61,.53,.398);
        float haze=clamp(.004/max(gl_FragCoord.w,.001)-.04,0.,.24);
        frag=vec4(mix(c,vec3(.78,.853,.94),haze),1.);
        return;
    }
    float rough=lite!=0?0.:.067*grain(q*68.)+.051*grain(q*21.)+.062*grain(q*4.4)+.04*grain(q*1.1);
    float occlusion=1.;
    if(m==1 || m==3){
        vec2 st=q*(m==1?vec2(1.86,3.55):vec2(1.48,2.95));
        st.x+=mod(floor(st.y),2.)*.5;
        float crack=edge(st+rough*.25);
        float fade=smoothstep(.04,.44,fwidth(st.y));
        c*=1.+.139*randomCell(st)+rough;
        c*=1.+(1.-fade)*(.067*smoothstep(.41,.46,crack)-.33*smoothstep(.451,.5,crack));
        if(m==1){
            float d=min(abs(distance(q,vec2(-21.5,-9))-2.45),abs(distance(q,vec2(21,-10))-2.55));
            if(d<.087)c=mix(c,vec3(.98,.48,.12),.9);
            occlusion=texture(texture0,(q+48.)/96.).g;
        }
    }else if(m==2){
        c*=1.+rough*1.42-.16*smoothstep(.027,.105,rough);
        c*=.93+.07*smoothstep(0.,2.85,p.y);
    }else if(m==4 || m==8 || m==5){
        float t=uv.y;
        if(m==4){
            c*=.87+.28*fract(t*19.)-.17*step(.91,fract(t*19.));
            if(edge(uv)>.447 || abs(uv.x-.5)<.018)c=col.rgb*1.15;
        }else if(m==8){
            c*=.7+.55*t;
            if(edge(uv)>.46 || abs(uv.x-.5)<.027 || abs(fract(uv.y*3.)-.5)>.461)c=vec3(.21,.17,.13);
        }else{
            c*=.92+rough+.067*randomCell(vec2(uv.x*13.,0));
            float e=edge(uv*vec2(2,3));
            c*=e>.42?.64:e>.365?1.13:e>.31?.72:1.;
            if(length((uv-vec2(.44,.45))*vec2(1.,1.76))<.029)c=vec3(.93,.69,.32);
        }
        c*=.77+.23*smoothstep(0.,.12,1.-t);
    }else if(m==6){
        vec2 st=vec2(abs(n.x)>.15?p.z:p.x,p.y)*vec2(4.5,6.);
        c*=.9+.2*cos(st.x*6.28)+.15*randomCell(st)-.22*step(.88,fract(st.y));
    }else if(m==7){
        c*=.97+rough+.23*randomCell(vec2(q.x*4.,1.))-.37*step(.966,fract(q.x*4.));
    }else if(m==9){
        vec2 a=uv*2.-1.;
        float x=abs(a.x),y=abs(a.y);
        bool A=abs(x-.42+.33*a.y)<.127 || (abs(a.y+.17)<.105 && x<.45);
        bool B=abs(a.x+.45)<.12 || abs(length(vec2(a.x-.05,y-.37))-.335)<.121 || (a.x<.05 && a.x>-.45 && (y<.12||abs(y-.72)<.105));
        if(col.r>col.b?A:B)c=vec3(1.,.945,.799);
        if(edge(uv)>.46)c=vec3(.95,.83,.62);
    }
    float d=max(0.,dot(n,normalize(vec3(-.72,1.,.48))));
    float sun=d>0.?sunLight(p)*d:0.;
    vec3 sky=vec3(.709,.758,.838)+.061*n.y;
    if(m!=1)occlusion*=.78+.22*smoothstep(0.,.94,p.y);
    c*=occlusion*(sky+sun*vec3(.61,.53,.398));
    float haze=smoothstep(7.,67.,1./max(gl_FragCoord.w,.001));
    frag=vec4(mix(c,vec3(.78,.853,.94),haze*.5),1.);
}
