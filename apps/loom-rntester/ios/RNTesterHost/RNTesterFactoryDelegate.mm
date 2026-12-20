#import "RNTesterFactoryDelegate.h"

#import "FlexibleSizeExampleView.h"
#import "UpdatePropertiesExampleView.h"

#import <React/RCTConstants.h>
#import <ReactCommon/RCTTurboModuleManager.h>
#import <NativeCxxModuleExample/NativeCxxModuleExample.h>

@implementation RNTesterFactoryDelegate

// W3C pointer events are off by default, as in an app that has not opted in; the pointer flow launches with `-loomW3CPointerEvents YES`.
+ (void)initialize
{
  if ([[NSUserDefaults standardUserDefaults] boolForKey:@"loomW3CPointerEvents"]) {
    RCTSetDispatchW3CPointerEvents(YES);
  }
}

- (std::shared_ptr<facebook::react::TurboModule>)getTurboModule:(const std::string &)name
                                                      jsInvoker:(std::shared_ptr<facebook::react::CallInvoker>)jsInvoker
{
  if (name == facebook::react::NativeCxxModuleExample::kModuleName) {
    return std::make_shared<facebook::react::NativeCxxModuleExample>(jsInvoker);
  }
  return [super getTurboModule:name jsInvoker:jsInvoker];
}

- (NSArray<id<RCTBridgeModule>> *)extraModulesForBridge:(__unused RCTBridge *)bridge
{
  return @[
    [[FlexibleSizeExampleViewManager alloc] initWithRootViewFactory:self.rootViewFactory],
    [[UpdatePropertiesExampleViewManager alloc] initWithRootViewFactory:self.rootViewFactory],
  ];
}

- (NSDictionary<NSString *, Class<RCTComponentViewProtocol>> *)thirdPartyFabricComponents
{
  NSMutableDictionary *dict = [super thirdPartyFabricComponents].mutableCopy;
  if (!dict[@"RNTMyNativeView"]) {
    dict[@"RNTMyNativeView"] = NSClassFromString(@"RNTMyNativeViewComponentView");
  }
  if (!dict[@"RNTesterTabsIOS"]) {
    dict[@"RNTesterTabsIOS"] = NSClassFromString(@"RNTesterTabsIOSComponentView");
  }
  if (!dict[@"SampleNativeComponent"]) {
    dict[@"SampleNativeComponent"] = NSClassFromString(@"RCTSampleNativeComponentComponentView");
  }
  return dict;
}

@end
