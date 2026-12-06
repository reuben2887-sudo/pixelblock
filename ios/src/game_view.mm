#import "game_view.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

static void releasePixels(void *, const void *data, size_t) {
    std::free(const_cast<void *>(data));
}

@implementation GameView

- (instancetype)initWithFrame:(CGRect)frame {
    if ((self = [super initWithFrame:frame])) {
        self.backgroundColor = [UIColor blackColor];
        self.opaque = YES;
        self.userInteractionEnabled = YES;
        self.layer.contentsGravity = kCAGravityResize;
        self.layer.magnificationFilter = kCAFilterNearest;
        self.layer.minificationFilter = kCAFilterNearest;
        self.layer.contentsScale = 1.0;
    }
    return self;
}

- (void)presentPixels:(const uint32_t *)pixels {
    const size_t bytes = 720 * 700 * 4;
    void *copy = std::malloc(bytes);
    if (!copy) return;
    std::memcpy(copy, pixels, bytes);
    CGDataProviderRef provider = CGDataProviderCreateWithData(
        nullptr, copy, bytes, releasePixels);
    if (!provider) {
        std::free(copy);
        return;
    }
    CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef image = CGImageCreate(
        720, 700, 8, 32, 720 * 4, space,
        kCGImageAlphaNoneSkipFirst | kCGBitmapByteOrder32Little,
        provider, nullptr, false, kCGRenderingIntentDefault);
    CGColorSpaceRelease(space);
    CGDataProviderRelease(provider);
    if (!image) return;
    self.layer.contents = (__bridge id)image;
    CGImageRelease(image);
}

- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    UITouch *touch = touches.anyObject;
    if (!touch) return;
    const CGPoint point = [touch locationInView:self];
    const CGFloat width = self.bounds.size.width;
    const CGFloat height = self.bounds.size.height;
    if (width <= 0 || height <= 0) return;
    const int x = (int)(point.x / width * 720.0);
    const int y = (int)(point.y / height * 700.0);
    [self.touchDelegate gameViewTappedAtX:x y:y];
}

@end
