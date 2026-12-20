package com.loom.rntester

import androidx.appcompat.app.AppCompatActivity
import com.facebook.react.uimanager.ThemedReactContext
import com.facebook.react.uimanager.ViewGroupManager
import com.facebook.react.views.view.ReactViewGroup

private class ReportFullyDrawnView(context: ThemedReactContext) : ReactViewGroup(context) {
  private val reactApplicationContext = context.reactApplicationContext
  private var didReportFullyDrawn = false

  override fun onLayout(changed: Boolean, left: Int, top: Int, right: Int, bottom: Int) {
    super.onLayout(changed, left, top, right, bottom)
    if (!didReportFullyDrawn) {
      didReportFullyDrawn = true
      (reactApplicationContext.currentActivity as? AppCompatActivity)?.fullyDrawnReporter?.removeReporter()
    }
  }
}

internal class ReportFullyDrawnViewManager : ViewGroupManager<ReactViewGroup>() {
  override fun getName(): String = "RNTReportFullyDrawnView"

  override fun createViewInstance(reactContext: ThemedReactContext): ReactViewGroup =
      ReportFullyDrawnView(reactContext)
}
