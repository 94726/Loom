package com.loom.rntester

import android.app.Application
import com.facebook.react.PackageList
import com.facebook.react.ReactApplication
import com.facebook.react.ReactHost
import com.facebook.react.ReactPackage
import com.facebook.react.bridge.NativeModule
import com.facebook.react.bridge.ReactApplicationContext
import com.facebook.react.uimanager.ViewManager
import com.facebook.react.defaults.DefaultReactHost.getDefaultReactHost
import com.facebook.react.ReactNativeApplicationEntryPoint.loadReactNative

class MainApplication : Application(), ReactApplication {
  override val reactHost: ReactHost by lazy {
    getDefaultReactHost(
        context = applicationContext,
        packageList =
            PackageList(this).packages.apply {
              add(
                  object : ReactPackage {
                    override fun createNativeModules(c: ReactApplicationContext): List<NativeModule> = emptyList()

                    override fun createViewManagers(c: ReactApplicationContext): List<ViewManager<*, *>> =
                        listOf(ReportFullyDrawnViewManager())
                  })
            })
  }

  override fun onCreate() {
    super.onCreate()
    loadReactNative(this)
  }
}
