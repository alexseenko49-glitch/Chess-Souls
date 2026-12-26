in vec3 vOP; uniform float uDissolve;
void main(){ if(uDissolve>0.){ float n=fbm3(vOP*9.)*.75+vnoise3(vOP*37.)*.25; if(n<uDissolve*1.05) discard; } }
