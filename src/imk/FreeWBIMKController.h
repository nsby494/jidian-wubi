#ifndef FREEWB_IMK_CONTROLLER_H
#define FREEWB_IMK_CONTROLLER_H

#import <InputMethodKit/InputMethodKit.h>

#include <string>
#include <vector>

@interface FreeWBIMKController : IMKInputController

// 由 MacIMKBridge 调用（均在 IMK 主线程）
- (void)updateToolbarProperties:(const std::vector<std::string> &)props;
- (void)setToolbarVisible:(BOOL)visible;
- (void)setCandidateTexts:(const std::vector<std::string> &)texts;
- (void)setPreeditText:(const std::string &)text;
- (void)setPreeditCaret:(int)caret;
- (void)setAuxText:(const std::string &)text;
- (void)setInputModeLabel:(NSString *)label;
- (void)openSettings;
- (void)openUserDataDir;

@end

#endif
