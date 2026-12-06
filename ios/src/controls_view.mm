#import "controls_view.h"

#include "core.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

@interface PadButton : UIButton
@property(nonatomic) int keyCode;
@property(nonatomic, strong) UIColor *normalColor;
@property(nonatomic, strong) UIColor *pressedColor;
@end

@implementation PadButton
@end

@protocol DPadViewDelegate <NSObject>
- (void)dpadDidPress:(int)key;
- (void)dpadDidRelease:(int)key;
@end

@interface DPadView : UIView
@property(nonatomic, weak) id<DPadViewDelegate> delegate;
@property(nonatomic, copy) void (^directionHandler)(int key, BOOL pressed);
@end

@implementation DPadView {
    int _activeKey;
}

- (instancetype)initWithFrame:(CGRect)frame {
    if ((self = [super initWithFrame:frame])) {
        self.backgroundColor = [UIColor clearColor];
        self.multipleTouchEnabled = NO;
        _activeKey = 0;
        [[NSNotificationCenter defaultCenter] addObserver:self
                                                 selector:@selector(applicationResigned)
                                                     name:UIApplicationWillResignActiveNotification
                                                   object:nil];
    }
    return self;
}

- (void)dealloc {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
}

- (void)applicationResigned {
    [self setActiveKey:0];
}

- (int)directionAtPoint:(CGPoint)point {
    const CGFloat side = CGRectGetWidth(self.bounds);
    if (side <= 0) return 0;
    const CGFloat center = side * 0.5;
    const CGFloat dx = point.x - center;
    const CGFloat dy = point.y - center;
    if (std::fabs(dx) < side * 0.06 && std::fabs(dy) < side * 0.06 &&
        _activeKey != 0) {
        return _activeKey;
    }
    if (std::fabs(dx) > std::fabs(dy)) {
        return dx < 0 ? VK_LEFT : VK_RIGHT;
    }
    return dy < 0 ? VK_UP : VK_DOWN;
}

- (void)setActiveKey:(int)key {
    if (key == _activeKey) return;
    if (_activeKey) {
        if (_directionHandler) _directionHandler(_activeKey, NO);
        [self.delegate dpadDidRelease:_activeKey];
    }
    _activeKey = key;
    if (_activeKey) {
        if (_directionHandler) _directionHandler(_activeKey, YES);
        [self.delegate dpadDidPress:_activeKey];
    }
    [self setNeedsDisplay];
}

- (void)updateForTouch:(UITouch *)touch {
    if (!touch) return;
    [self setActiveKey:[self directionAtPoint:[touch locationInView:self]]];
}

- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self updateForTouch:touches.anyObject];
}

- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self updateForTouch:touches.anyObject];
}

- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self setActiveKey:0];
}

- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self setActiveKey:0];
}

- (void)drawRect:(CGRect)rect {
    (void)rect;
    const CGFloat side = CGRectGetWidth(self.bounds);
    if (side <= 0) return;
    const CGFloat arm = side / 3.0;

    UIColor *body = [UIColor colorWithRed:244 / 255.0 green:244 / 255.0 blue:244 / 255.0 alpha:1.0];
    UIBezierPath *vertical = [UIBezierPath bezierPathWithRoundedRect:
        CGRectMake(arm, 0, arm, side) cornerRadius:3];
    UIBezierPath *horizontal = [UIBezierPath bezierPathWithRoundedRect:
        CGRectMake(0, arm, side, arm) cornerRadius:3];
    [body setFill];
    [vertical fill];
    [horizontal fill];

    if (_activeKey) {
        CGRect active = CGRectZero;
        switch (_activeKey) {
            case VK_UP: active = CGRectMake(arm, 0, arm, arm); break;
            case VK_DOWN: active = CGRectMake(arm, arm * 2, arm, arm); break;
            case VK_LEFT: active = CGRectMake(0, arm, arm, arm); break;
            case VK_RIGHT: active = CGRectMake(arm * 2, arm, arm, arm); break;
            default: break;
        }
        if (!CGRectIsEmpty(active)) {
            UIBezierPath *highlight = [UIBezierPath bezierPathWithRoundedRect:active cornerRadius:3];
            [[UIColor colorWithRed:215 / 255.0 green:215 / 255.0 blue:215 / 255.0 alpha:1.0] setFill];
            [highlight fill];
        }
    }

    UIColor *arrowColor = [UIColor colorWithRed:184 / 255.0 green:134 / 255.0 blue:11 / 255.0 alpha:1.0];
    [arrowColor setFill];
    const CGFloat center = side * 0.5;
    const CGFloat tip = 7;
    const CGFloat base = 6;

    UIBezierPath *up = [UIBezierPath bezierPath];
    [up moveToPoint:CGPointMake(center, arm * 0.5 - tip)];
    [up addLineToPoint:CGPointMake(center - base, arm * 0.5 + 5)];
    [up addLineToPoint:CGPointMake(center + base, arm * 0.5 + 5)];
    [up closePath]; [up fill];

    UIBezierPath *down = [UIBezierPath bezierPath];
    [down moveToPoint:CGPointMake(center, arm * 2.5 + tip)];
    [down addLineToPoint:CGPointMake(center - base, arm * 2.5 - 5)];
    [down addLineToPoint:CGPointMake(center + base, arm * 2.5 - 5)];
    [down closePath]; [down fill];

    UIBezierPath *left = [UIBezierPath bezierPath];
    [left moveToPoint:CGPointMake(arm * 0.5 - tip, center)];
    [left addLineToPoint:CGPointMake(arm * 0.5 + 5, center - base)];
    [left addLineToPoint:CGPointMake(arm * 0.5 + 5, center + base)];
    [left closePath]; [left fill];

    UIBezierPath *right = [UIBezierPath bezierPath];
    [right moveToPoint:CGPointMake(arm * 2.5 + tip, center)];
    [right addLineToPoint:CGPointMake(arm * 2.5 - 5, center - base)];
    [right addLineToPoint:CGPointMake(arm * 2.5 - 5, center + base)];
    [right closePath]; [right fill];
}

@end

@interface ControlsView () <DPadViewDelegate>
@end

@implementation ControlsView {
    UIView *_separator;
    DPadView *_dpad;
    PadButton *_confirm;
    PadButton *_pause;
    PadButton *_restart;
    PadButton *_undo;
    PadButton *_menu;
    PadButton *_sound;
    UIImpactFeedbackGenerator *_lightFeedback;
    UIImpactFeedbackGenerator *_mediumFeedback;
}

- (instancetype)initWithFrame:(CGRect)frame {
    if ((self = [super initWithFrame:frame])) {
        self.backgroundColor = [self color:0xf1d34a];
        self.multipleTouchEnabled = YES;

        _separator = [[UIView alloc] initWithFrame:CGRectZero];
        _separator.backgroundColor = [self color:0xd4a900];
        _separator.hidden = YES;
        [self addSubview:_separator];

        _dpad = [[DPadView alloc] initWithFrame:CGRectZero];
        _dpad.delegate = self;
        [self addSubview:_dpad];

        _confirm = [self makeButton:@"A" key:VK_SPACE color:0xe34b59 pressed:0xf06a76 textColor:0xf4f4f4];
        _pause = [self makeButton:@"B" key:'P' color:0xe34b59 pressed:0xf06a76 textColor:0xf4f4f4];
        _restart = [self makeButton:@"R" key:'R' color:0xf4f4f4 pressed:0xd7d7d7 textColor:0xb8860b];
        _undo = [self makeButton:@"Z" key:'Z' color:0xf4f4f4 pressed:0xd7d7d7 textColor:0xb8860b];
        _menu = [self makeButton:@"MENU" key:VK_ESCAPE color:0x5c668e pressed:0x7681a8 textColor:0xf4f4f4];
        _sound = [self makeButton:@"SOUND" key:'M' color:0x5c668e pressed:0x7681a8 textColor:0xf4f4f4];

        _restart.layer.borderWidth = 0;
        _undo.layer.borderWidth = 0;
        _confirm.titleLabel.font = [UIFont fontWithName:@"Menlo-Bold" size:26];
        _pause.titleLabel.font = [UIFont fontWithName:@"Menlo-Bold" size:22];
        _menu.titleLabel.font = [UIFont fontWithName:@"Menlo-Bold" size:10];
        _sound.titleLabel.font = [UIFont fontWithName:@"Menlo-Bold" size:10];

        _lightFeedback = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleLight];
        _mediumFeedback = [[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleMedium];
        [_lightFeedback prepare];
        [_mediumFeedback prepare];
    }
    return self;
}

- (PadButton *)makeButton:(NSString *)title
                      key:(int)key
                    color:(uint32_t)color
                  pressed:(uint32_t)pressed
                textColor:(uint32_t)titleColor {
    PadButton *button = [[PadButton alloc] initWithFrame:CGRectZero];
    button.keyCode = key;
    button.normalColor = [self color:color];
    button.pressedColor = [self color:pressed];
    [button setTitle:title forState:UIControlStateNormal];
    [button setTitleColor:[self color:titleColor] forState:UIControlStateNormal];
    button.titleLabel.font = [UIFont fontWithName:@"Menlo-Bold" size:18];
    button.backgroundColor = button.normalColor;
    button.layer.borderColor = [self color:0x11162a].CGColor;
    button.layer.borderWidth = 2;
    button.layer.cornerRadius = 3;
    [button addTarget:self action:@selector(press:) forControlEvents:UIControlEventTouchDown];
    [button addTarget:self action:@selector(release:) forControlEvents:
        UIControlEventTouchUpInside | UIControlEventTouchUpOutside |
        UIControlEventTouchCancel | UIControlEventTouchDragExit];
    [self addSubview:button];
    return button;
}

- (void)setDpadDirectionHandler:(void (^)(int, BOOL))handler {
    _dpad.directionHandler = handler;
}

- (UIColor *)color:(uint32_t)rgb {
    return [UIColor colorWithRed:((rgb >> 16) & 0xff) / 255.0
                           green:((rgb >> 8) & 0xff) / 255.0
                            blue:(rgb & 0xff) / 255.0
                           alpha:1.0];
}

- (void)press:(PadButton *)sender {
    sender.backgroundColor = sender.pressedColor;
    if (sender == _confirm || sender == _pause) {
        [_mediumFeedback impactOccurred];
        [_mediumFeedback prepare];
    } else {
        [_lightFeedback impactOccurred];
        [_lightFeedback prepare];
    }
    [self.delegate controlsKeyDown:sender.keyCode];
}

- (void)release:(PadButton *)sender {
    sender.backgroundColor = sender.normalColor;
    [self.delegate controlsKeyUp:sender.keyCode];
}

- (void)dpadDidPress:(int)key {
    [_lightFeedback impactOccurred];
    [_lightFeedback prepare];
    [self.delegate controlsKeyDown:key];
}

- (void)dpadDidRelease:(int)key {
    [self.delegate controlsKeyUp:key];
}

- (void)layoutSubviews {
    [super layoutSubviews];
    const CGFloat width = self.bounds.size.width;
    const CGFloat fullHeight = self.bounds.size.height;
    if (width <= 0 || fullHeight <= 0) return;
    const CGFloat height = fullHeight - _bottomInset;

    _separator.frame = CGRectMake(0, 0, width, 3);

    const CGFloat utilityWidth = 40;
    const CGFloat utilityHeight = 28;
    _restart.frame = CGRectMake(14, 10, utilityWidth, utilityHeight);
    _undo.frame = CGRectMake(14 + utilityWidth + 8, 10, utilityWidth, utilityHeight);

    const CGFloat arm = 46;
    const CGFloat side = arm * 3;
    const CGFloat dpadLeft = 14;
    const CGFloat dpadTop = std::max<CGFloat>(50, (height - side) / 2 + 2);
    _dpad.frame = CGRectMake(dpadLeft, dpadTop, side, side);

    const CGFloat large = 64;
    const CGFloat small = 56;
    const CGFloat aLeft = width - 18 - large;
    const CGFloat aTop = std::max<CGFloat>(58, height * 0.30);
    _confirm.frame = CGRectMake(aLeft, aTop, large, large);
    _confirm.layer.cornerRadius = large / 2;
    _pause.frame = CGRectMake(aLeft - small - 10, aTop + 46, small, small);
    _pause.layer.cornerRadius = small / 2;

    const CGFloat pillWidth = 60;
    const CGFloat pillHeight = 26;
    const CGFloat pillGap = 10;
    const CGFloat pillsLeft = (width - pillWidth * 2 - pillGap) / 2;
    const CGFloat pillsTop = height - 12 - pillHeight;
    _menu.frame = CGRectMake(pillsLeft, pillsTop, pillWidth, pillHeight);
    _sound.frame = CGRectMake(pillsLeft + pillWidth + pillGap, pillsTop, pillWidth, pillHeight);
    _menu.layer.cornerRadius = pillHeight / 2;
    _sound.layer.cornerRadius = pillHeight / 2;
}

@end
