#import <UIKit/UIKit.h>

@protocol GameViewTouchDelegate <NSObject>
- (void)gameViewTappedAtX:(int)x y:(int)y;
@end

@interface GameView : UIView
@property(nonatomic, weak) id<GameViewTouchDelegate> touchDelegate;
- (void)presentPixels:(const uint32_t *)pixels;
@end
