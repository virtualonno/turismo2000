#ifndef BACKGROUND_SURFACE_H
#define BACKGROUND_SURFACE_H

/* A frame, depth buffer or texture in GS memory, with the rectangle of it that
   is drawn to or shown. */
struct BackgroundSurface {
    int base;                   /* word address in GS memory, negative when there is none */
    int format;                 /* GS pixel storage format */
    int width, height;
    int viewX, viewY, viewWidth, viewHeight;
    int fieldMode;              /* draw the lines of the current field only */
    int scanMask;
    int displayEnabled;

#ifdef __cplusplus
    BackgroundSurface();
    BackgroundSurface(int format, int width, int height);
    /* Takes size and view from another surface and memory of its own. */
    BackgroundSurface(const BackgroundSurface *other, int format);
    BackgroundSurface &operator=(const BackgroundSurface &other);
    ~BackgroundSurface();

    int address() const { return base; }
    void setBase(int address);
    void setSize(int newWidth, int newHeight);
    void setFormat(int newFormat);
    void setView(int x, int y, int newWidth, int newHeight);

    void bindAccumFrame();
    void bindDrawFrame();
    void bindDepthBuffer();
    void bindTexture();
    void show();
    void applyViewport();

    int allocate();
    int allocate(int size);
    void release();
#endif
};

#endif
