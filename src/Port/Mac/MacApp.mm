// port: the mac window, event loop, keyboard and controllers, folders and dev aids.
#import <Cocoa/Cocoa.h>
#import <GameController/GameController.h>
#import <QuartzCore/CAMetalLayer.h>

#include "MacWindow.h"
#include "PortApp.h"

#include <execinfo.h>
#include <mach/mach.h>
#include <mach/mach_vm.h>
#include <pthread.h>
#include <signal.h>
#include <unistd.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr uint32_t VideoWidth = 1280;
constexpr uint32_t VideoHeight = 720;
NSString* const AppName = @"Emergence Day";

int (*GGame)(int, char**);
int GArgc;
char** GArgv;
CAMetalLayer* GLayer;
volatile bool GKeys[128];
std::atomic<bool> GQuitRequested{false};
std::string GCommandLine;
std::atomic<bool> GTextOpen{false};

void* GameThread(void*)
{
    @autoreleasepool {
        port::ExitApp(GGame(GArgc, GArgv));
    }
    return nullptr;
}

void InstallKeyMonitor()
{
    NSEventMask mask = NSEventMaskKeyDown | NSEventMaskKeyUp | NSEventMaskFlagsChanged;
    [NSEvent addLocalMonitorForEventsMatchingMask:mask handler:^NSEvent*(NSEvent* event) {
        const unsigned short code = event.keyCode;
        if (code >= 128)
            return event;
        if (event.type == NSEventTypeFlagsChanged)
            return event;
        // command key shortcuts stay with the system
        if (event.modifierFlags & NSEventModifierFlagCommand)
            return event;
        // a key held when the text field opens is still released
        if (event.type == NSEventTypeKeyUp)
            GKeys[code] = false;
        if (GTextOpen)
            return event;
        GKeys[code] = event.type == NSEventTypeKeyDown;
        return nil;
    }];
}

// the standard menus: the app menu, full screen in View, and the Window menu
void BuildMenuBar()
{
    NSMenu* bar = [NSMenu new];
    auto AddMenu = [&](NSString* title) {
        NSMenuItem* item = [bar addItemWithTitle:title action:nil keyEquivalent:@""];
        NSMenu* menu = [[NSMenu alloc] initWithTitle:title];
        item.submenu = menu;
        return menu;
    };
    NSMenu* app = AddMenu(AppName);
    [app addItemWithTitle:[@"Hide " stringByAppendingString:AppName] action:@selector(hide:) keyEquivalent:@"h"];
    NSMenuItem* hideOthers = [app addItemWithTitle:@"Hide Others" action:@selector(hideOtherApplications:) keyEquivalent:@"h"];
    hideOthers.keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagOption;
    [app addItemWithTitle:@"Show All" action:@selector(unhideAllApplications:) keyEquivalent:@""];
    [app addItem:[NSMenuItem separatorItem]];
    [app addItemWithTitle:[@"Quit " stringByAppendingString:AppName] action:@selector(terminate:) keyEquivalent:@"q"];

    NSMenu* view = AddMenu(@"View");
    NSMenuItem* full = [view addItemWithTitle:@"Enter Full Screen" action:@selector(toggleFullScreen:) keyEquivalent:@"f"];
    full.keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagControl;

    NSMenu* window = AddMenu(@"Window");
    [window addItemWithTitle:@"Minimize" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
    [window addItemWithTitle:@"Zoom" action:@selector(performZoom:) keyEquivalent:@""];
    NSApp.windowsMenu = window;
    NSApp.mainMenu = bar;
}

// xinput's button bits
enum : uint16_t {
    PadUp = 0x1, PadDown = 0x2, PadLeft = 0x4, PadRight = 0x8, PadStart = 0x10, PadBack = 0x20, PadThumbL = 0x40,
    PadThumbR = 0x80, PadBumperL = 0x100, PadBumperR = 0x200, PadA = 0x1000, PadB = 0x2000, PadX = 0x4000, PadY = 0x8000,
};

// dev aid: EDAY_PAD_SEQ="a@5-5.2,ly+@10-14" holds a control between two times in seconds. a "1:" prefix sends it
// to pad 1 instead of pad 0, and a pad named this way counts as connected.
struct SeqItem {
    std::string Name;
    double Start, End;
    uint32_t Pad;
};


const std::vector<SeqItem>& PadSequence()
{
    static const std::vector<SeqItem> items = [] {
        std::vector<SeqItem> out;
        const char* text = getenv("EDAY_PAD_SEQ");
        std::string rest = text ? text : "";
        while (!rest.empty()) {
            const size_t comma = rest.find(',');
            std::string body = rest.substr(0, comma);
            rest = comma == std::string::npos ? "" : rest.substr(comma + 1);
            uint32_t pad = 0;
            if (body.size() > 2 && body[1] == ':' && body[0] >= '0' && body[0] <= '3') {
                pad = static_cast<uint32_t>(body[0] - '0');
                body = body.substr(2);
            }
            const size_t at = body.find('@');
            const size_t dash = body.find('-', at);
            if (at != std::string::npos && dash != std::string::npos)
                out.push_back({body.substr(0, at), atof(body.c_str() + at + 1), atof(body.c_str() + dash + 1), pad});
        }
        return out;
    }();
    return items;
}

void Press(port::PadState* state, const std::string& name)
{
    static const struct { const char* Name; uint16_t Bit; } buttons[] = {
        {"a", PadA}, {"b", PadB}, {"x", PadX}, {"y", PadY}, {"lb", PadBumperL}, {"rb", PadBumperR},
        {"start", PadStart}, {"back", PadBack}, {"up", PadUp}, {"down", PadDown}, {"left", PadLeft},
        {"right", PadRight}, {"ls", PadThumbL}, {"rs", PadThumbR},
    };
    for (const auto& button : buttons) {
        if (name == button.Name)
            state->Buttons |= button.Bit;
    }
    if (name == "lt") state->LeftTrigger = 255;
    if (name == "rt") state->RightTrigger = 255;
    if (name == "lx+") state->LeftX = 32767;
    if (name == "lx-") state->LeftX = -32768;
    if (name == "ly+") state->LeftY = 32767;
    if (name == "ly-") state->LeftY = -32768;
    if (name == "rx+") state->RightX = 32767;
    if (name == "rx-") state->RightX = -32768;
    if (name == "ry+") state->RightY = 32767;
    if (name == "ry-") state->RightY = -32768;
}

int16_t StickValue(float value)
{
    return static_cast<int16_t>(value < 0.f ? value * 32768.f : value * 32767.f);
}

void CrashHandler(int signalNumber, siginfo_t* info, void* context);

void InstallCrashHandler(int signalNumber)
{
    struct sigaction action = {};
    action.sa_sigaction = CrashHandler;
    action.sa_flags = SA_SIGINFO;
    sigaction(signalNumber, &action, nullptr);
}

// the other threads' stacks, by their frame pointers: a race shows its other side
void PrintOtherThreads()
{
    thread_act_array_t threads = nullptr;
    mach_msg_type_number_t threadCount = 0;
    const thread_t own = mach_thread_self();
    if (task_threads(mach_task_self(), &threads, &threadCount) != KERN_SUCCESS)
        return;
    for (mach_msg_type_number_t i = 0; i < threadCount; i++) {
        if (threads[i] == own)
            continue;
        thread_suspend(threads[i]);
        arm_thread_state64_t state;
        mach_msg_type_number_t stateCount = ARM_THREAD_STATE64_COUNT;
        if (thread_get_state(threads[i], ARM_THREAD_STATE64, thread_state_t(&state), &stateCount) != KERN_SUCCESS)
            continue;
        void* frames[24] = {reinterpret_cast<void*>(arm_thread_state64_get_pc(state)), reinterpret_cast<void*>(arm_thread_state64_get_lr(state))};
        int count = 2;
        uintptr_t frame = arm_thread_state64_get_fp(state);
        while (count < 24 && frame != 0) {
            uintptr_t pair[2] = {};
            mach_vm_size_t read = 0;
            if (mach_vm_read_overwrite(mach_task_self(), frame, sizeof(pair), mach_vm_address_t(pair), &read) != KERN_SUCCESS || pair[1] == 0)
                break;
            frames[count++] = reinterpret_cast<void*>(pair[1] & 0x0000ffffffffffff);
            if (pair[0] <= frame)
                break;
            frame = pair[0];
        }
        write(STDERR_FILENO, "thread:\n", 8);
        backtrace_symbols_fd(frames, count, STDERR_FILENO);
    }
}

// dev aid: a crash prints its stack to stderr, since the system does not always write a report
void CrashHandler(int signalNumber, siginfo_t* info, void* context)
{
    void* frames[64];
    const int count = backtrace(frames, 64);
    char header[96];
    const int length = snprintf(header, sizeof(header), "crash backtrace (signal %d, address %p):\n", signalNumber,
                                info ? info->si_addr : nullptr);
    write(STDERR_FILENO, header, length > 0 ? size_t(length) : 0);
    // a leaf function has no frame of its own in the backtrace
    void* place = reinterpret_cast<void*>(arm_thread_state64_get_pc(static_cast<ucontext_t*>(context)->uc_mcontext->__ss));
    backtrace_symbols_fd(&place, 1, STDERR_FILENO);
    backtrace_symbols_fd(frames, count, STDERR_FILENO);
    const arm_thread_state64_t& state = static_cast<ucontext_t*>(context)->uc_mcontext->__ss;
    for (int i = 0; i < 29; i++) {
        const int size = snprintf(header, sizeof(header), "x%-2d %016llx%s", i, state.__x[i], i % 4 == 3 || i == 28 ? "\n" : "  ");
        write(STDERR_FILENO, header, size > 0 ? size_t(size) : 0);
    }
    static std::atomic<bool> printed{false};
    if (!printed.exchange(true))
        PrintOtherThreads();
    signal(signalNumber, SIG_DFL);
    raise(signalNumber);
}

}

@interface GameView : NSView
@end

@implementation GameView
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)wantsUpdateLayer { return YES; }
- (CALayer*)makeBackingLayer { return GLayer; }
@end

// appkit's own terminate would run static destructors under the running game thread
@interface AppDelegate : NSObject <NSApplicationDelegate>
@end

@implementation AppDelegate
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)sender
{
    GQuitRequested = true;
    return NSTerminateCancel;
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender { return NO; }
@end

@interface WindowDelegate : NSObject <NSWindowDelegate>
@end

@implementation WindowDelegate
- (BOOL)windowShouldClose:(NSWindow*)sender
{
    GQuitRequested = true;
    return NO;
}
@end


namespace port {

void* MacMetalLayer()
{
    return (__bridge void*)GLayer;
}

int RunApp(int (*game)(int, char**), int argc, char** argv)
{
    setvbuf(stdout, nullptr, _IOLBF, 0);
#if !__has_feature(address_sanitizer)
    // asan reports these itself
    InstallCrashHandler(SIGSEGV);
    InstallCrashHandler(SIGBUS);
    // an abort (NOT_PORTED, NOT_DECOMPILED) shows where it came from too
    InstallCrashHandler(SIGABRT);
    InstallCrashHandler(SIGTRAP);
    InstallCrashHandler(SIGILL);
#endif
    GGame = game;
    GArgc = argc;
    GArgv = argv;
    for (int i = 1; i < argc; i++) {
        if (i > 1)
            GCommandLine += ' ';
        GCommandLine += argv[i];
    }

    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        static AppDelegate* delegate = [AppDelegate new];
        static WindowDelegate* windowDelegate = [WindowDelegate new];
        NSApp.delegate = delegate;
        BuildMenuBar();
        InstallKeyMonitor();

        GLayer = [CAMetalLayer layer];
        GLayer.pixelFormat = MTLPixelFormatBGRA8Unorm;
        GLayer.drawableSize = CGSizeMake(VideoWidth, VideoHeight);
        GLayer.framebufferOnly = NO;
        GLayer.contentsGravity = kCAGravityResizeAspect;
        GLayer.backgroundColor = CGColorGetConstantColor(kCGColorBlack);

        const NSRect frame = NSMakeRect(0, 0, VideoWidth, VideoHeight);
        const NSWindowStyleMask style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                        NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
        NSWindow* window = [[NSWindow alloc] initWithContentRect:frame styleMask:style backing:NSBackingStoreBuffered defer:NO];
        window.title = AppName;
        window.delegate = windowDelegate;
        window.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
        GameView* view = [[GameView alloc] initWithFrame:frame];
        view.wantsLayer = YES;
        window.contentView = view;
        [window center];
        [window makeKeyAndOrderFront:nil];
        [window makeFirstResponder:view];
        [NSApp activateIgnoringOtherApps:YES];
    }

    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, 64 * 1024 * 1024);
    pthread_t thread;
    pthread_create(&thread, &attributes, GameThread, nullptr);

    [NSApp run];
    return 0;
}

void ExitApp(int code)
{
    // without the destructors of the globals: other threads still use them
    std::fflush(nullptr);
    std::_Exit(code);
}

bool QuitRequested()
{
    return GQuitRequested;
}

// pad 0 is the keyboard together with the first controller; the other pads are the next controllers
void ReadPad(uint32_t index, PadState* state)
{
    *state = {};
    NSArray<GCController*>* controllers = GCController.controllers;
    GCController* controller = index < controllers.count ? controllers[index] : nil;
    if (GCExtendedGamepad* pad = controller.extendedGamepad) {
        state->Connected = true;
        const auto Set = [&](bool pressed, uint16_t bit) {
            if (pressed)
                state->Buttons |= bit;
        };
        Set(pad.dpad.up.pressed, PadUp);
        Set(pad.dpad.down.pressed, PadDown);
        Set(pad.dpad.left.pressed, PadLeft);
        Set(pad.dpad.right.pressed, PadRight);
        Set(pad.buttonMenu.pressed, PadStart);
        Set(pad.buttonOptions.pressed, PadBack);
        Set(pad.leftThumbstickButton.pressed, PadThumbL);
        Set(pad.rightThumbstickButton.pressed, PadThumbR);
        Set(pad.leftShoulder.pressed, PadBumperL);
        Set(pad.rightShoulder.pressed, PadBumperR);
        Set(pad.buttonA.pressed, PadA);
        Set(pad.buttonB.pressed, PadB);
        Set(pad.buttonX.pressed, PadX);
        Set(pad.buttonY.pressed, PadY);
        state->LeftX = StickValue(pad.leftThumbstick.xAxis.value);
        state->LeftY = StickValue(pad.leftThumbstick.yAxis.value);
        state->RightX = StickValue(pad.rightThumbstick.xAxis.value);
        state->RightY = StickValue(pad.rightThumbstick.yAxis.value);
        state->LeftTrigger = static_cast<uint8_t>(pad.leftTrigger.value * 255.f);
        state->RightTrigger = static_cast<uint8_t>(pad.rightTrigger.value * 255.f);
    }

    // the seconds count from the 30th call, the first pictures can take long
    static NSDate* sequenceStart = nil;
    static int calls = 0;
    if (index == 0 && ++calls == 30)
        sequenceStart = [NSDate date];
    const double now = sequenceStart ? -[sequenceStart timeIntervalSinceNow] : -1.0;
    for (const SeqItem& item : PadSequence()) {
        if (item.Pad == index) {
            state->Connected = true;
            if (now >= item.Start && now < item.End)
                Press(state, item.Name);
        }
    }
    if (index != 0)
        return;
    state->Connected = true;

    // keys: return start, delete back, space a, b, x, y, q/e bumpers, z/c stick clicks, wasd left stick, arrows right
    // stick, r/t triggers, ijkl the dpad
    static const struct { int Key; uint16_t Bit; } keyButtons[] = {
        {36, PadStart}, {51, PadBack}, {49, PadA}, {11, PadB}, {7, PadX}, {16, PadY}, {12, PadBumperL},
        {14, PadBumperR}, {6, PadThumbL}, {8, PadThumbR}, {34, PadUp}, {40, PadDown}, {38, PadLeft}, {37, PadRight},
    };
    for (const auto& map : keyButtons) {
        if (GKeys[map.Key])
            state->Buttons |= map.Bit;
    }
    if (GKeys[15]) state->RightTrigger = 255;
    if (GKeys[17]) state->LeftTrigger = 255;
    if (GKeys[13]) state->LeftY = 32767;
    if (GKeys[1]) state->LeftY = -32768;
    if (GKeys[2]) state->LeftX = 32767;
    if (GKeys[0]) state->LeftX = -32768;
    if (GKeys[126]) state->RightY = 32767;
    if (GKeys[125]) state->RightY = -32768;
    if (GKeys[124]) state->RightX = 32767;
    if (GKeys[123]) state->RightX = -32768;
}

void SetPadVibration(uint32_t, uint16_t, uint16_t)
{
}

void AskText(const char16_t* prompt, const char16_t* suggested, uint32_t maxLength, std::function<void(const char16_t*)> done)
{
    // EDAY_TEXT answers without a window, for test runs
    if (const char* answer = getenv("EDAY_TEXT")) {
        const std::string text = answer;
        done(std::u16string(text.begin(), text.end()).c_str());
        return;
    }
    const auto ToString = [](const char16_t* text) {
        const std::u16string copy = text ? text : u"";
        return [NSString stringWithCharacters:reinterpret_cast<const unichar*>(copy.data()) length:copy.size()];
    };
    NSString* title = ToString(prompt);
    NSString* start = ToString(suggested);
    dispatch_async(dispatch_get_main_queue(), ^{
        NSAlert* alert = [NSAlert new];
        alert.messageText = title;
        [alert addButtonWithTitle:@"OK"];
        [alert addButtonWithTitle:@"Cancel"];
        NSTextField* field = [[NSTextField alloc] initWithFrame:NSMakeRect(0, 0, 260, 24)];
        field.stringValue = start;
        alert.accessoryView = field;
        alert.window.initialFirstResponder = field;
        GTextOpen = true;
        const NSModalResponse response = [alert runModal];
        GTextOpen = false;
        if (response != NSAlertFirstButtonReturn) {
            done(nullptr);
            return;
        }
        std::u16string text;
        NSString* value = field.stringValue;
        for (NSUInteger i = 0; i < value.length && i < maxLength; i++)
            text += static_cast<char16_t>([value characterAtIndex:i]);
        done(text.c_str());
    });
}

void FlushLogNow() { std::fflush(stderr); }

const char* GameRoot()
{
    // EDAY_GAME names the disc folder; otherwise the working folder, when it holds default.xex
    static const std::string root = [] {
        const char* named = getenv("EDAY_GAME");
        std::string path = named ? named : "";
        if (path.empty()) {
            char here[4096];
            if (getcwd(here, sizeof(here)))
                path = here;
        }
        while (path.size() > 1 && path.back() == '/')
            path.pop_back();
        if (access((path + "/default.xex").c_str(), R_OK) != 0) {
            std::fprintf(stderr, "no game data in %s: set EDAY_GAME to the folder holding default.xex\n", path.c_str());
            std::exit(1);
        }
        return path;
    }();
    return root.c_str();
}

const char* StoragePath()
{
    // EDAY_STORAGE overrides the folder, so parallel test runs keep apart
    static const std::string path = [] {
        if (const char* named = getenv("EDAY_STORAGE")) {
            [NSFileManager.defaultManager createDirectoryAtPath:@(named) withIntermediateDirectories:YES attributes:nil error:nil];
            return std::string(named);
        }
        @autoreleasepool {
            NSArray<NSString*>* folders = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES);
            NSString* folder = [folders.firstObject stringByAppendingPathComponent:AppName];
            [NSFileManager.defaultManager createDirectoryAtPath:folder withIntermediateDirectories:YES attributes:nil error:nil];
            return std::string(folder.fileSystemRepresentation);
        }
    }();
    return path.c_str();
}

const char* CommandLine()
{
    return GCommandLine.c_str();
}

}

