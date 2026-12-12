/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

package com.facebook.react.views.text

import android.graphics.RenderNode
import android.os.Build
import android.os.Handler
import android.os.HandlerThread
import android.os.Looper
import android.os.Process
import android.text.Layout
import androidx.annotation.RequiresApi
import java.util.concurrent.CountDownLatch
import java.util.concurrent.atomic.AtomicInteger

/**
 * Loom: plain text recorded off the main thread. A paragraph's prepared layout is drawn into a `RenderNode` on a
 * background thread; the view's `onDraw` then draws that node, one call, instead of recording every glyph run on the
 * main thread. API 29+ (`RenderNode`); `setprop debug.loom.async_text 0` turns it off.
 */
@RequiresApi(Build.VERSION_CODES.Q)
internal class LoomAsyncText private constructor(val layout: Layout) {
  val node = RenderNode("LoomText")
  private val done = CountDownLatch(1)
  private val state = AtomicInteger(PENDING)
  @Volatile var recorded = false
    private set

  val cancelled: Boolean
    get() = state.get() == CANCELLED

  /**
   * Main thread: the recording, when it is ready. A recording the worker has not started is made here instead of
   * waiting behind the ones queued before it; one the worker is making is waited for (a layout is never drawn on two
   * threads).
   */
  fun await() {
    if (state.compareAndSet(PENDING, RUNNING)) {
      record()
    } else {
      done.await()
    }
  }

  /** The recording is no longer wanted: the worker skips it if it has not started. */
  fun cancel() {
    if (state.compareAndSet(PENDING, CANCELLED)) {
      done.countDown()
    }
  }

  private fun claim(): Boolean = state.compareAndSet(PENDING, RUNNING)

  private fun record() {
    try {
      node.setPosition(0, 0, layout.width, layout.height)
      node.clipToBounds = false
      val canvas = node.beginRecording()
      try {
        layout.draw(canvas)
      } finally {
        node.endRecording()
      }
      recorded = true
    } catch (ignored: Throwable) {
      recorded = false
    } finally {
      done.countDown()
    }
  }

  companion object {
    private const val PENDING = 0
    private const val RUNNING = 1
    private const val CANCELLED = 2

    val enabled: Boolean by lazy {
      Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q && systemProperty("debug.loom.async_text") != "0"
    }

    private val main = Handler(Looper.getMainLooper())
    private val worker: Handler by lazy {
      val thread = HandlerThread("LoomAsyncText", Process.THREAD_PRIORITY_DISPLAY)
      thread.start()
      Handler(thread.looper)
    }

    /** Records `layout` in the background; `onDone` runs on the main thread when it is ready. */
    fun record(layout: Layout, onDone: (LoomAsyncText) -> Unit): LoomAsyncText {
      val recording = LoomAsyncText(layout)
      worker.post {
        if (recording.claim()) {
          recording.record()
        }
        if (!recording.cancelled) {
          main.post { onDone(recording) }
        }
      }
      return recording
    }

    private fun systemProperty(name: String): String? =
        try {
          Class.forName("android.os.SystemProperties").getMethod("get", String::class.java).invoke(null, name)
              as? String
        } catch (ignored: Throwable) {
          null
        }
  }
}
