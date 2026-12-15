/**
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 *
 * @flow strict-local
 * @format
 */

'use strict';

import VirtualizedLists from '@react-native/virtualized-lists';
import {elementsThatOverlapOffsets} from '@react-native/virtualized-lists/Lists/VirtualizeUtils';
import {startTransition} from 'react';

const BaseVirtualizedList = VirtualizedLists.VirtualizedList;

/**
 * Loom: true when JavaScript runs on the main (UI) thread. Native code answers
 * through the UI manager host object; anything else (stock Fabric, an older
 * binary) reads as false.
 */
function isJavaScriptOnMainThread(): boolean {
  try {
    // $FlowFixMe[prop-missing]
    return global.nativeFabricUIManager?.loomJsOnMain === true;
  } catch (e) {
    return false;
  }
}

// The window at rest when the list has no `windowSize`, in screens.
const WINDOW = 9;
// The share of the screens beyond the visible one that goes ahead of the scroll direction.
const AHEAD_SHARE = 5 / 8;
// While moving, the window also reaches the next `LEAD_MS` of travel ahead, up to `MAX_LEAD` screens.
const LEAD_MS = 300;
const MAX_LEAD = 4;
// Slower than this (px/ms) keeps the last direction.
const MOVING = 0.1;

/**
 * The rendered window: `windowSize` screens at rest (`WINDOW` without one), the extra ones mostly ahead of the
 * direction the list last scrolled (down at first), plus the next `LEAD_MS` of travel ahead while it moves, so a
 * small window does not blank on a fling and shrinks back once it stops. The rows already rendered inside it
 * stay; up to `batch` new ones are added per update, visible first, then ahead, then behind.
 */
function windowAhead(
  props: any,
  batch: number,
  prev: {first: number, last: number},
  listMetrics: any,
  scrollMetrics: any,
  backward: boolean,
  windowSize: number,
): {first: number, last: number} {
  const itemCount = props.getItemCount(props.data);
  if (itemCount === 0) {
    return {first: 0, last: -1};
  }
  const {offset, velocity, visibleLength, zoomScale = 1} = scrollMetrics;
  const visibleBegin = Math.max(0, offset);
  const visibleEnd = visibleBegin + visibleLength;
  const extra = Math.max(0, windowSize - 1) * visibleLength;
  const ahead =
    extra * AHEAD_SHARE +
    Math.min(MAX_LEAD * visibleLength, Math.abs(velocity) * LEAD_MS);
  const behind = extra * (1 - AHEAD_SHARE);
  const overscanBegin = Math.max(0, visibleBegin - (backward ? ahead : behind));
  const overscanEnd = visibleEnd + (backward ? behind : ahead);
  // Rows a fling rendered ahead stay once it stops: they are about to be scrolled to, and unmounting them
  // only to mount them again doubles the work.
  const keepAhead = extra * AHEAD_SHARE + MAX_LEAD * visibleLength;
  const keepBegin = backward ? Math.max(0, visibleBegin - keepAhead) : overscanBegin;
  const keepEnd = backward ? overscanEnd : visibleEnd + keepAhead;
  const lastItemOffset =
    listMetrics.getCellMetricsApprox(itemCount - 1, props).offset * zoomScale;
  if (lastItemOffset < overscanBegin) {
    // Scrolled past the content (it shrank): the last rows.
    return {first: Math.max(0, itemCount - 1 - batch), last: itemCount - 1};
  }
  let [keepFirst, overscanFirst, first, last, overscanLast, keepLast] = elementsThatOverlapOffsets(
    [keepBegin, overscanBegin, visibleBegin, visibleEnd, overscanEnd, keepEnd],
    props,
    listMetrics,
    zoomScale,
  );
  overscanFirst = overscanFirst ?? 0;
  first = first ?? Math.max(0, overscanFirst);
  overscanLast = overscanLast ?? itemCount - 1;
  keepFirst = keepFirst ?? 0;
  keepLast = keepLast ?? itemCount - 1;
  last = last ?? Math.min(overscanLast, first + batch - 1);
  // The rendered rows that touch the visible ones and are still inside the window stay.
  if (prev.last >= prev.first && prev.first <= last + 1 && prev.last >= first - 1) {
    first = Math.max(keepFirst, Math.min(first, prev.first));
    last = Math.min(keepLast, Math.max(last, prev.last));
  }
  const isNew = (index: number) => index < prev.first || index > prev.last;
  let added = 0;
  for (let index = first; index <= last; index++) {
    added += isNew(index) ? 1 : 0;
  }
  // Ahead first, then behind, a batch at a time.
  while (added < batch) {
    if (!backward && last < overscanLast) {
      last++;
      added += isNew(last) ? 1 : 0;
    } else if (backward && first > overscanFirst) {
      first--;
      added += isNew(first) ? 1 : 0;
    } else if (first > overscanFirst) {
      first--;
      added += isNew(first) ? 1 : 0;
    } else if (last < overscanLast) {
      last++;
      added += isNew(last) ? 1 : 0;
    } else {
      break;
    }
  }
  return {first, last};
}

/**
 * With JavaScript on the main thread a render pass blocks touches and frames
 * for as long as it runs. A scroll moves the render window by several rows at
 * once, and rendering those rows in one synchronous pass is what janks. The
 * window update is not urgent (the rows being added are off screen, and the
 * list already shows placeholders for them), so it is scheduled as a
 * transition: React then renders it in slices and yields to frames and input
 * between them.
 *
 * Only the windowing update (`_updateCellsToRender`) becomes a transition.
 * Layout, data and scroll-to updates keep their ordinary priority.
 */
// $FlowFixMe[incompatible-type]
class LoomVirtualizedList extends BaseVirtualizedList {
  _loomInCellsUpdate: boolean = false;
  _loomBackward: boolean = false;

  _adjustCellsAroundViewport(
    props: any,
    cellsAroundViewport: {first: number, last: number},
    pendingScrollUpdateCount: number,
  ): {first: number, last: number} {
    const {visibleLength} = this._scrollMetrics;
    if (
      props.disableVirtualization ||
      pendingScrollUpdateCount > 0 ||
      visibleLength <= 0 ||
      this._listMetrics.getContentLength() <= 0 ||
      this._nestedChildLists.size() > 0
    ) {
      // $FlowFixMe[prop-missing]
      return super._adjustCellsAroundViewport(
        props,
        cellsAroundViewport,
        pendingScrollUpdateCount,
      );
    }
    const {velocity} = this._scrollMetrics;
    if (velocity > MOVING || velocity < -MOVING) {
      this._loomBackward = velocity < 0;
    }
    return windowAhead(
      props,
      props.maxToRenderPerBatch ?? 10,
      cellsAroundViewport,
      this._listMetrics,
      this._scrollMetrics,
      this._loomBackward,
      props.windowSize ?? WINDOW,
    );
  }

  constructor(props: any) {
    super(props);
    // $FlowFixMe[prop-missing]
    const original = this._updateCellsToRender;
    // $FlowFixMe[cannot-write]
    this._updateCellsToRender = (onUpdateComplete?: () => void) => {
      this._loomInCellsUpdate = true;
      try {
        original(onUpdateComplete);
      } finally {
        this._loomInCellsUpdate = false;
      }
    };
  }

  // $FlowFixMe[incompatible-type]
  setState(partialState: any, callback?: () => void): void {
    // An app can opt out with `global.__loomListTransitions = false`.
    if (
      this._loomInCellsUpdate &&
      onMainThread &&
      // $FlowFixMe[prop-missing]
      global.__loomListTransitions !== false
    ) {
      startTransition(() => {
        super.setState(partialState, callback);
      });
      return;
    }
    super.setState(partialState, callback);
  }
}

const onMainThread = isJavaScriptOnMainThread();

/**
 * Loom mounts rows cheaply, so the window grows in smaller, more frequent batches (a batch's rows land within a
 * frame's budget). Props a list passes win.
 */
// $FlowFixMe[prop-missing]
LoomVirtualizedList.defaultProps = {
  maxToRenderPerBatch: 5,
  updateCellsBatchingPeriod: 16,
};

// $FlowFixMe[incompatible-type]
const LoomVirtualizedListComponent: typeof BaseVirtualizedList =
  LoomVirtualizedList;

export default LoomVirtualizedListComponent;
