#import <UIKit/UIKit.h>

@protocol ControlsDelegate <NSObject>
- (void)controlsKeyDown:(int)key;
- (void)controlsKeyUp:(int)key;
@end

@interface ControlsView : UIView
@property(nonatomic, weak) id<ControlsDelegate> delegate;
@property(nonatomic) CGFloat bottomInset;
- (void)setDpadDirectionHandler:(void (^)(int key, BOOL pressed))handler;
@end
