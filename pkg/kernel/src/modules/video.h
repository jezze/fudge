struct video_interface
{

    struct node node;
    struct video_state *state;
    struct video_state local;
    unsigned int preferredwidth;
    unsigned int preferredheight;
    unsigned int (*setcmap)(unsigned int count, void *data);
    void (*setmode)(unsigned int width, unsigned int height, unsigned int bpp);
    void (*flush)(unsigned int x, unsigned int y, unsigned int width, unsigned int height);
    unsigned int (*createresource)(struct message_videoresource *videoresource);
    unsigned int (*submit)(unsigned int count, void *data);
    unsigned int (*checkmode)(unsigned int width, unsigned int height, unsigned int bpp);
    void (*detect)(void);
    void (*disable)(void);

};

void video_notifychange(struct video_interface *interface);
void video_registerinterface(struct video_interface *interface);
void video_unregisterinterface(struct video_interface *interface);
void video_initinterface(struct video_interface *interface, unsigned long framebuffer, unsigned int (*setcmap)(unsigned int count, void *data), void (*setmode)(unsigned int width, unsigned int height, unsigned int bpp));
