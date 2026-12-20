#import <React-RCTAppDelegate/RCTDefaultReactNativeFactoryDelegate.h>

@class RCTRootViewFactory;

@interface RNTesterFactoryDelegate : RCTDefaultReactNativeFactoryDelegate

@property (nonatomic, weak) RCTRootViewFactory *rootViewFactory;

@end
