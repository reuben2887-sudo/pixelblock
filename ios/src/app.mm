#import <UIKit/UIKit.h>
#import <AVFoundation/AVFoundation.h>

#import "controls_view.h"
#import "game_view.h"

#include "session.hpp"

#include <algorithm>
#include <array>
#include <memory>

@interface GameViewController : UIViewController <GameViewTouchDelegate, ControlsDelegate>
@end

@implementation GameViewController {
    Renderer renderer_;
    Audio audio_;
    std::unique_ptr<Session> session_;
    Input input_;
    GameView *gameView_;
    ControlsView *controlsView_;
    CADisplayLink *displayLink_;
    CFTimeInterval lastFrame_;
    CFTimeInterval repeatAt_[4];
    UISelectionFeedbackGenerator *selectionFeedback_;
    std::array<bool, 256> pendingPress_;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = [UIColor blackColor];
    pendingPress_.fill(false);
    ui::setJapanese([NSLocale.preferredLanguages.firstObject hasPrefix:@"ja"]);

    gameView_ = [[GameView alloc] initWithFrame:CGRectZero];
    gameView_.touchDelegate = self;
    [self.view addSubview:gameView_];

    controlsView_ = [[ControlsView alloc] initWithFrame:CGRectZero];
    controlsView_.delegate = self;
    [self.view addSubview:controlsView_];

    __weak GameViewController *weakSelf = self;
    [controlsView_ setDpadDirectionHandler:^(int key, BOOL pressed) {
        GameViewController *strongSelf = weakSelf;
        if (!strongSelf) return;
        if (pressed) [strongSelf controlsKeyDown:key];
        else [strongSelf controlsKeyUp:key];
    }];

    selectionFeedback_ = [[UISelectionFeedbackGenerator alloc] init];
    [selectionFeedback_ prepare];

    session_ = std::make_unique<Session>(audio_);

    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(stopLink:)
                                                 name:UIApplicationWillResignActiveNotification
                                               object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:self
                                             selector:@selector(startLink:)
                                                 name:UIApplicationDidBecomeActiveNotification
                                               object:nil];
}

- (void)dealloc {
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    [displayLink_ invalidate];
}

- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    [UIApplication sharedApplication].idleTimerDisabled = YES;
    [self startLink:nil];
}

- (void)viewDidDisappear:(BOOL)animated {
    [super viewDidDisappear:animated];
    [UIApplication sharedApplication].idleTimerDisabled = NO;
    [self stopLink:nil];
}

- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    const UIEdgeInsets safe = self.view.safeAreaInsets;
    const CGFloat width = self.view.bounds.size.width;
    const CGFloat height = self.view.bounds.size.height;

    // Reserve a conservative center cutout only on notched iPhones. Dynamic
    // Island phones get a narrower reservation so the menu wordmark keeps a
    // readable size; older notches use the wider reservation. iPads and
    // non-notched devices keep the regular safe-area layout.
    CGFloat cutoutWidth = 0.0;
    bool island = false;
    if (width > 0 && width < 500.0) {
        // Newer iPhones are taller and at least 393pt wide; this remains true
        // when an older SDK reports a legacy top inset for Dynamic Island.
        if ((width >= 393.0 && height >= 850.0) || safe.top >= 58.0) {
            cutoutWidth = 128.0;
            island = true;
        } else if (safe.top >= 40.0) {
            cutoutWidth = 200.0;
        }
    }
    const bool hasCutout = cutoutWidth > 0.0;
    if (hasCutout) {
        const CGFloat scale = kScreenWidth / width;
        const CGFloat cutout = cutoutWidth * scale;
        ui::setCutout(static_cast<float>((kScreenWidth - cutout) * 0.5),
                      static_cast<float>((kScreenWidth + cutout) * 0.5),
                      static_cast<float>(safe.top * scale), island);
    } else {
        ui::setCutout(0.0f, 0.0f, 0.0f, false);
    }
    const CGFloat top = hasCutout ? 0.0f : safe.top;
    const CGFloat available = std::max<CGFloat>(0, height - top);

    // Phones fit the board to the full width; iPad and unfolded screens shrink
    // it so the control band keeps a usable height in either orientation.
    const CGFloat controlsMin = std::min<CGFloat>(240.0, height * 0.34);
    CGFloat gameHeight = width * 700.0 / 720.0;
    gameHeight = std::min(gameHeight, std::max<CGFloat>(0, available - controlsMin));
    CGFloat gameWidth = gameHeight * 720.0 / 700.0;
    if (gameWidth > width) {
        gameWidth = width;
        gameHeight = gameWidth * 700.0 / 720.0;
    }
    gameView_.frame = CGRectMake((width - gameWidth) * 0.5, top, gameWidth, gameHeight);

    const CGFloat controlsTop = top + gameHeight;
    controlsView_.bottomInset = safe.bottom;
    controlsView_.frame = CGRectMake(0, controlsTop, width,
                                     std::max<CGFloat>(0, height - controlsTop));
}

- (BOOL)prefersStatusBarHidden { return YES; }
- (BOOL)prefersHomeIndicatorAutoHidden { return YES; }
- (UIInterfaceOrientationMask)supportedInterfaceOrientations {
    if (UI_USER_INTERFACE_IDIOM() == UIUserInterfaceIdiomPad) {
        return UIInterfaceOrientationMaskAll;
    }
    return UIInterfaceOrientationMaskPortrait;
}

- (void)startLink:(NSNotification *)note {
    (void)note;
    if (displayLink_) return;
    lastFrame_ = 0;
    const CFTimeInterval now = CACurrentMediaTime();
    for (int i = 0; i < 4; ++i) repeatAt_[i] = now + 0.30;
    displayLink_ = [CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)];
    displayLink_.preferredFramesPerSecond = 60;
    [displayLink_ addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
}

- (void)stopLink:(NSNotification *)note {
    (void)note;
    if (session_) session_->pauseForBackground();
    [displayLink_ invalidate];
    displayLink_ = nil;
    input_.down.fill(false);
    input_.pressed.fill(false);
    pendingPress_.fill(false);
}

- (void)tick:(CADisplayLink *)link {
    (void)link;
    const CFTimeInterval now = CACurrentMediaTime();
    float dt = 0.0f;
    if (lastFrame_ > 0) {
        dt = static_cast<float>(std::min<CFTimeInterval>(0.05, now - lastFrame_));
    }
    lastFrame_ = now;

    static const int directions[4] = {VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN};
    for (int i = 0; i < 4; ++i) {
        const int key = directions[i];
        if (input_.down[key]) {
            if (now >= repeatAt_[i]) {
                input_.pressed[key] = true;
                repeatAt_[i] = now + 0.09;
            }
        } else {
            repeatAt_[i] = now + 0.30;
        }
    }

    for (int i = 0; i < 256; ++i) {
        if (pendingPress_[i]) input_.pressed[i] = true;
    }
    session_->update(dt, input_);
    session_->render(renderer_);
    [gameView_ presentPixels:renderer_.pixels()];
    input_.pressed.fill(false);
    pendingPress_.fill(false);
    input_.mouseClick = false;
}

- (void)gameViewTappedAtX:(int)x y:(int)y {
    if (!session_->inMenu()) return;
    [selectionFeedback_ selectionChanged];
    [selectionFeedback_ prepare];
    input_.mouseX = x;
    input_.mouseY = y;
    input_.mouseClick = true;
}

- (void)controlsKeyDown:(int)key {
    input_.down[key] = true;
    input_.pressed[key] = true;
    pendingPress_[key] = true;
    static const int directions[4] = {VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN};
    for (int i = 0; i < 4; ++i) {
        if (directions[i] == key) repeatAt_[i] = CACurrentMediaTime() + 0.30;
    }
}

- (void)controlsKeyUp:(int)key {
    input_.down[key] = false;
}

@end

@interface AppDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow *window;
@end

@implementation AppDelegate

- (BOOL)application:(UIApplication *)application
    didFinishLaunchingWithOptions:(NSDictionary *)launchOptions {
    (void)application;
    (void)launchOptions;

    NSError *error = nil;
    AVAudioSession *session = [AVAudioSession sharedInstance];
    [session setCategory:AVAudioSessionCategoryAmbient error:&error];
    [session setActive:YES error:&error];

    self.window = [[UIWindow alloc] initWithFrame:[UIScreen mainScreen].bounds];
    self.window.rootViewController = [[GameViewController alloc] init];
    [self.window makeKeyAndVisible];
    return YES;
}

@end

int main(int argc, char *argv[]) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass([AppDelegate class]));
    }
}
