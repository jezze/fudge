struct shader
{

    unsigned int *words;
    unsigned int count;
    unsigned int wide;
    char **lines;
    unsigned int nlines;
    unsigned int tokens;

};

extern struct shader shader_seascape;
extern struct shader shader_cubelines;
extern struct shader shader_flame;
extern struct shader shader_proteanclouds;
extern struct shader shader_cineshader;
extern struct shader shader_starnest;
extern struct shader shader_basewarp;
extern struct shader shader_waves;
extern struct shader shader_tunnel;
extern struct shader shader_julia;
extern struct shader shader_clouds;
extern struct shader shader_spheres;
