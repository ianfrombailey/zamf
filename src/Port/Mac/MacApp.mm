// the mac platform layer: a cocoa window with a legacy opengl 2.1 context, the mouse as the single touch, the
// keyboard for text entry and back, and the platform services in PortApp.h.
#import <Cocoa/Cocoa.h>
#include <OpenGL/gl.h>

#include "PortApp.h"
#include "PortGame.h"
#include "PortMac.h"
#include "PortSocial.h"

#include <cstdlib>
#include <string>
#include <sys/stat.h>
#include <vector>

namespace {

// the game's layout size, the window's starting content size in points
const CGFloat kLayoutWidth = 1280.0;
const CGFloat kLayoutHeight = 768.0;

std::string s_assetsDir;
std::string s_supportDir;
bool s_started;

std::string L_Utf8(NSString* text)
{
    return text != nil ? std::string([text UTF8String]) : std::string();
}

NSString* L_NS(const std::string& text)
{
    return [NSString stringWithUTF8String:text.c_str()];
}

}

@interface ZamfView : NSOpenGLView
@end

@implementation ZamfView

- (BOOL)acceptsFirstResponder
{
    return YES;
}

- (BOOL)acceptsFirstMouse:(NSEvent*)event
{
    return YES;
}

// a point in backing pixels with y down, as android gives touches in surface pixels.
- (NSPoint)surfacePoint:(NSEvent*)event
{
    NSPoint point = [self convertPoint:[event locationInWindow] fromView:nil];
    NSRect bounds = [self bounds];
    CGFloat scale = [self wantsBestResolutionOpenGLSurface] ? [self convertSizeToBacking:bounds.size].width / bounds.size.width
                                                            : 1.0;
    return NSMakePoint(point.x * scale, (bounds.size.height - point.y) * scale);
}

// dev aid: a scripted run (ZAMF_TAPS) ignores the real mouse.
static bool L_ScriptedInput()
{
    static const bool s_scripted = getenv("ZAMF_TAPS") != nullptr;
    return s_scripted;
}

- (void)mouseDown:(NSEvent*)event
{
    if (L_ScriptedInput())
        return;
    NSPoint point = [self surfacePoint:event];
    port::game::TouchDown(static_cast<float>(point.x), static_cast<float>(point.y));
}

- (void)mouseDragged:(NSEvent*)event
{
    if (L_ScriptedInput())
        return;
    NSPoint point = [self surfacePoint:event];
    port::game::TouchMove(static_cast<float>(point.x), static_cast<float>(point.y));
}

- (void)mouseUp:(NSEvent*)event
{
    if (L_ScriptedInput())
        return;
    NSPoint point = [self surfacePoint:event];
    port::game::TouchUp(static_cast<float>(point.x), static_cast<float>(point.y));
}

- (void)keyDown:(NSEvent*)event
{
    unsigned short code = [event keyCode];
    if (port::KeyboardActive()) {
        if (code == 36 || code == 76) { // return, keypad enter
            port::KeyboardEnter();
            return;
        }
        if (code == 51) { // delete
            port::KeyboardBackspace();
            return;
        }
        NSString* characters = [event characters];
        if ([characters length] > 0 && [characters characterAtIndex:0] >= 0x20 && [characters characterAtIndex:0] != 0x7f) {
            port::KeyboardType(L_Utf8(characters));
            return;
        }
    }
    if (code == 53) // escape is android's back key
        port::game::Key(4);
}

@end

@interface ZamfDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate>
@property(strong) NSWindow* window;
@property(strong) ZamfView* view;
@property(strong) NSTimer* timer;
@end

@implementation ZamfDelegate

- (void)applicationDidFinishLaunching:(NSNotification*)notification
{
    NSRect frame = NSMakeRect(0, 0, kLayoutWidth, kLayoutHeight);
    self.window = [[NSWindow alloc] initWithContentRect:frame
                                              styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                                        NSWindowStyleMaskMiniaturizable
                                                backing:NSBackingStoreBuffered
                                                  defer:NO];
    [self.window setTitle:@"Zombies Ate My Friends"];
    [self.window setDelegate:self];
    [self.window center];

    NSOpenGLPixelFormatAttribute attributes[] = {NSOpenGLPFAOpenGLProfile, NSOpenGLProfileVersionLegacy,
        NSOpenGLPFADoubleBuffer, NSOpenGLPFAColorSize, 24, NSOpenGLPFAAlphaSize, 8, NSOpenGLPFADepthSize, 24,
        NSOpenGLPFAStencilSize, 8, NSOpenGLPFAAccelerated, 0};
    NSOpenGLPixelFormat* format = [[NSOpenGLPixelFormat alloc] initWithAttributes:attributes];
    self.view = [[ZamfView alloc] initWithFrame:frame pixelFormat:format];
    [self.view setWantsBestResolutionOpenGLSurface:getenv("ZAMF_LOWRES") == nullptr];
    [self.window setContentView:self.view];
    [self.window makeKeyAndOrderFront:nil];
    [self.window makeFirstResponder:self.view];
    [NSApp activateIgnoringOtherApps:YES];

    [[self.view openGLContext] makeCurrentContext];
    GLint swapInterval = 1;
    [[self.view openGLContext] setValues:&swapInterval forParameter:NSOpenGLContextParameterSwapInterval];

    // the drawable is in backing pixels only with the best resolution surface (ZAMF_LOWRES turns that off)
    NSSize size = [self.view wantsBestResolutionOpenGLSurface] ? [self.view convertSizeToBacking:[self.view bounds].size]
                                                               : [self.view bounds].size;
    port::game::StartInfo info;
    info.width = static_cast<int>(size.width);
    info.height = static_cast<int>(size.height);
    NSString* language = [[NSLocale preferredLanguages] firstObject];
    info.language = port::mac::IosLanguage(L_Utf8(language));
    port::game::Start(info);
    glViewport(0, 0, info.width, info.height);
    s_started = true;

    self.timer = [NSTimer timerWithTimeInterval:1.0 / 60.0
                                         target:self
                                       selector:@selector(tick:)
                                       userInfo:nil
                                        repeats:YES];
    [[NSRunLoop currentRunLoop] addTimer:self.timer forMode:NSRunLoopCommonModes];
}

- (void)tick:(NSTimer*)timer
{
    [[self.view openGLContext] makeCurrentContext];
    extern int g_macFrame;
    g_macFrame++;
    port::game::Frame();
    port::mac::DumpFrame();
    [[self.view openGLContext] flushBuffer];
}

- (void)copyFriendCode:(id)sender
{
    std::string code = port::social::MakeFriendCode();
    if (code.empty()) {
        port::ShowAlert("Friend Code", "Your friend code is ready once you are playing an episode.", "OK");
        return;
    }
    port::SetClipboard(code);
    port::ShowAlert("Friend Code", "Your friend code is on the clipboard. Send it to a friend so they can add you.",
        "OK");
}

- (void)addFriendFromText:(NSString*)text
{
    std::string name;
    if (text != nil && port::social::AddFriendFromCode(L_Utf8(text), &name))
        port::ShowAlert("Friend Added", name + " is now on your friends list.", "OK");
    else
        port::ShowAlert("Friend Code", "That is not a friend code.", "OK");
}

- (void)addFriendFromClipboard:(id)sender
{
    [self addFriendFromText:[[NSPasteboard generalPasteboard] stringForType:NSPasteboardTypeString]];
}

- (void)saveFriendCode:(id)sender
{
    std::string code = port::social::MakeFriendCode();
    if (code.empty()) {
        port::ShowAlert("Friend Code", "Your friend code is ready once you are playing an episode.", "OK");
        return;
    }
    NSSavePanel* panel = [NSSavePanel savePanel];
    [panel setNameFieldStringValue:@"zamf-friend-code.txt"];
    if ([panel runModal] == NSModalResponseOK)
        [L_NS(code) writeToURL:[panel URL] atomically:YES encoding:NSUTF8StringEncoding error:nil];
}

- (void)openFriendCode:(id)sender
{
    NSOpenPanel* panel = [NSOpenPanel openPanel];
    if ([panel runModal] != NSModalResponseOK)
        return;
    [self addFriendFromText:[NSString stringWithContentsOfURL:[panel URL] encoding:NSUTF8StringEncoding error:nil]];
}

- (void)windowDidMiniaturize:(NSNotification*)notification
{
    port::game::Pause();
}

- (void)windowDidDeminiaturize:(NSNotification*)notification
{
    port::game::Resume();
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender
{
    return YES;
}

- (void)applicationWillTerminate:(NSNotification*)notification
{
    [self.timer invalidate];
    if (s_started) {
        [[self.view openGLContext] makeCurrentContext];
        port::game::Destroy();
    }
}

@end

namespace port {

std::string AssetsDir()
{
    return s_assetsDir;
}

std::string FilesDir()
{
    return s_supportDir + "/files";
}

std::string CacheDir()
{
    return s_supportDir + "/cache";
}

std::string Language()
{
    return mac::IosLanguage(L_Utf8([[NSLocale preferredLanguages] firstObject]));
}

std::string Country()
{
    NSString* country = [[NSLocale currentLocale] countryCode];
    return country != nil ? L_Utf8(country) : std::string("US");
}

void Present()
{
    [[NSOpenGLContext currentContext] flushBuffer];
}

// shown later on the main thread without blocking the caller, as AJTUI.ShowAlert did on the ui thread.
void ShowAlert(const std::string& title, const std::string& message, const std::string& button)
{
    NSString* titleText = L_NS(title);
    NSString* messageText = L_NS(message);
    NSString* buttonText = L_NS(button.empty() ? std::string("OK") : button);
    dispatch_async(dispatch_get_main_queue(), ^{
        NSAlert* alert = [[NSAlert alloc] init];
        [alert setMessageText:titleText];
        [alert setInformativeText:messageText];
        [alert addButtonWithTitle:buttonText];
        [alert runModal];
    });
}

void OpenUrl(const std::string& url)
{
    NSURL* target = [NSURL URLWithString:L_NS(url)];
    if (target != nil)
        [[NSWorkspace sharedWorkspace] openURL:target];
}

void SetClipboard(const std::string& text)
{
    NSPasteboard* board = [NSPasteboard generalPasteboard];
    [board clearContents];
    [board setString:L_NS(text) forType:NSPasteboardTypeString];
}

void Quit()
{
    [NSApp terminate:nil];
}

// typing goes to the window's key handler; there is no on-screen keyboard to show.
void ShowKeyboard(bool visible)
{
}

}

namespace port::mac {

// AJTDeviceInfo.GetiOSCompatibleDeviceLanguage: the language part, with chinese split into simplified and
// traditional.
std::string IosLanguage(const std::string& preferred)
{
    std::string language = preferred.substr(0, preferred.find('-'));
    if (language.empty())
        return "en";
    if (language == "zh")
        return preferred.find("Hans") != std::string::npos || preferred.find("CN") != std::string::npos ? "zh-Hans"
                                                                                                         : "zh-Hant";
    return language;
}

// dev aid: with ZAMF_DUMP_DIR set, every ZAMF_DUMP_EVERY'th frame (default 60) is written there as a ppm.
void DumpFrame()
{
    static const char* s_dir = getenv("ZAMF_DUMP_DIR");
    static int s_every = getenv("ZAMF_DUMP_EVERY") != nullptr ? atoi(getenv("ZAMF_DUMP_EVERY")) : 60;
    static int s_frame;
    if (s_dir == nullptr || s_every <= 0 || s_frame++ % s_every != 0)
        return;
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int width = viewport[2];
    int height = viewport[3];
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    char path[1024];
    snprintf(path, sizeof(path), "%s/frame%05d.ppm", s_dir, s_frame - 1);
    FILE* file = fopen(path, "wb");
    if (file == nullptr)
        return;
    fprintf(file, "P6\n%d %d\n255\n", width, height);
    for (int y = height - 1; y >= 0; y--)
        fwrite(&pixels[static_cast<size_t>(y) * width * 3], 1, static_cast<size_t>(width) * 3, file);
    fclose(file);
}

int Run(int argc, char** argv)
{
    @autoreleasepool {
        const char* assets = getenv("ZAMF_ASSETS");
        NSString* bundled = [[[NSBundle mainBundle] resourcePath] stringByAppendingPathComponent:@"assets"];
        if (assets != nullptr)
            s_assetsDir = assets;
        else if ([[NSFileManager defaultManager] fileExistsAtPath:[bundled stringByAppendingPathComponent:@"data.blpk"]])
            s_assetsDir = L_Utf8(bundled);
#ifdef ZAMF_DEV_ASSETS
        else
            s_assetsDir = ZAMF_DEV_ASSETS;
#endif
        NSString* support = [NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES)
            firstObject];
        s_supportDir = L_Utf8([support stringByAppendingPathComponent:@"zamf"]);
        // dev aid: ZAMF_DATA puts the save and cache somewhere else
        if (const char* data = getenv("ZAMF_DATA"))
            s_supportDir = data;
        mkdir(s_supportDir.c_str(), 0755);

        NSApplication* app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];

        NSMenu* menuBar = [[NSMenu alloc] init];
        NSMenuItem* appItem = [[NSMenuItem alloc] init];
        [menuBar addItem:appItem];
        NSMenu* appMenu = [[NSMenu alloc] init];
        [appMenu addItemWithTitle:@"Quit Zombies Ate My Friends" action:@selector(terminate:) keyEquivalent:@"q"];
        [appItem setSubmenu:appMenu];

        ZamfDelegate* delegate = [[ZamfDelegate alloc] init];
        NSMenuItem* friendsItem = [[NSMenuItem alloc] init];
        [menuBar addItem:friendsItem];
        NSMenu* friendsMenu = [[NSMenu alloc] initWithTitle:@"Friends"];
        [[friendsMenu addItemWithTitle:@"Copy My Friend Code" action:@selector(copyFriendCode:) keyEquivalent:@""]
            setTarget:delegate];
        [[friendsMenu addItemWithTitle:@"Add Friend from Clipboard" action:@selector(addFriendFromClipboard:)
                         keyEquivalent:@""] setTarget:delegate];
        [friendsMenu addItem:[NSMenuItem separatorItem]];
        [[friendsMenu addItemWithTitle:@"Save My Friend Code\u2026" action:@selector(saveFriendCode:) keyEquivalent:@""]
            setTarget:delegate];
        [[friendsMenu addItemWithTitle:@"Add Friend from File\u2026" action:@selector(openFriendCode:) keyEquivalent:@""]
            setTarget:delegate];
        [friendsItem setSubmenu:friendsMenu];
        [app setMainMenu:menuBar];
        [app setDelegate:delegate];
        [app run];
    }
    return 0;
}

}
