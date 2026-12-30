struct shader
{

    unsigned int *words;
    unsigned int count;
    unsigned int wide;
    char **lines;
    unsigned int nlines;
    unsigned int tokens;

};

extern struct shader shader_waves;
extern struct shader shader_tunnel;
extern struct shader shader_julia;
extern struct shader shader_clouds;
extern struct shader shader_spheres;
