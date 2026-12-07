struct audio_interface
{

    struct resource resource;
    unsigned int rate;
    unsigned int channels;
    unsigned int bits;
    unsigned int (*setformat)(unsigned int rate, unsigned int channels, unsigned int bits);
    unsigned int (*write)(void *buffer, unsigned int count);
    unsigned int (*getqueued)(void);

};

void audio_registerinterface(struct audio_interface *interface);
void audio_unregisterinterface(struct audio_interface *interface);
void audio_initinterface(struct audio_interface *interface, unsigned int (*setformat)(unsigned int rate, unsigned int channels, unsigned int bits), unsigned int (*write)(void *buffer, unsigned int count), unsigned int (*getqueued)(void));
