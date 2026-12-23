---
aside: false
---

# Coming from FlatList

LoomList takes most of FlatList's props with the same names and meanings, so moving a list over
usually means changing the import and the props listed below. This page lists what changes and what to check afterwards.

## Change the import

```tsx
import {LoomList} from '@react-native-loom/list';

<LoomList data={items} keyExtractor={i => i.id} renderItem={({item}) => <Row item={item} />} />
```

`keyExtractor` is required: LoomList identifies items by key, not by position.

## Props that map directly

`data`, `renderItem`, `keyExtractor`, `horizontal`, `numColumns`, `ListHeaderComponent`,
`ListFooterComponent`, `ListEmptyComponent`, `initialScrollIndex`, `onEndReached`,
`onEndReachedThreshold`, `onViewableItemsChanged`, `refreshControl`, `extraData` and
`contentContainerStyle` (its padding) work as you know them. SectionList's `sections`,
`renderSectionHeader`, `renderSectionFooter` and `stickySectionHeaders` work the same way too.
FlashList's `getItemType` and `estimatedItemSize` work the same as in FlashList.

## Scroll props

LoomList scrolls with its own native scroller and passes these ScrollView props to it: `onScroll`, `onScrollBeginDrag`, `onScrollEndDrag`, `onMomentumScrollBegin`, `onMomentumScrollEnd`, `scrollEventThrottle`, `scrollEnabled`, `bounces`, `overScrollMode`, `nestedScrollEnabled`, `keyboardDismissMode`, `keyboardShouldPersistTaps`, `snapToInterval`, `snapToOffsets`, `snapToAlignment`, `decelerationRate`, `pagingEnabled`, `scrollsToTop`, `contentInset` and `scrollIndicatorInsets`. The scroll events carry the content offset, content size and viewport.

A scroll source (`useScrollSource`) follows a LoomList like a ScrollView: pass it as `onScroll`, and views bound to `scroll.y` move with the list on the UI thread, with no JavaScript. `x` and `y` are the content offset, as in the scroll events. To run your own code as well, use `scroll.with(handler)`.

`refreshControl` replaces `onRefresh` and `refreshing`, `columnGap` and `masonry` replace `columnWrapperStyle`, and `windowSize`, `initialNumToRender`, `maxToRenderPerBatch`, `updateCellsBatchingPeriod` and `removeClippedSubviews` have no counterpart: rows are recycled natively, so there is no window to tune.

## Props to replace

### `inverted`

Same (flips the list as FlatList does; not with sticky rows or `reorderable`). For a chat, `alignItemsAtEnd` and `maintainScrollAtEnd` keep normal order ([Chats](/docs/lists/scrolling#chats))

### `getItemLayout`

Accepted, not needed: rows are measured natively as they are placed

### `stickyHeaderIndices`

Same (ListHeaderComponent is index 0), or `isStickyItem`

### `maintainVisibleContentPosition`

Accepted, always on: adding items above doesn't move what the user sees (`autoscrollToTopThreshold` is ignored)

### `viewabilityConfig`

Same: `itemVisiblePercentThreshold`, `viewAreaCoveragePercentThreshold`, `minimumViewTime`

### `ItemSeparatorComponent`

Draw it in the row, using `previous` or `next` from `renderItem`

Development builds warn about props LoomList doesn't support.

## Check your rows

The one real change is that rows are recycled natively. After switching, open the screen in a
development build and scroll. If a row type falls back to values mode, the console and the DevTools
Compiler tab say why, and [Rows and state](/docs/lists/rows#what-doesn-t) lists the usual fixes.
A list whose rows all bind scrolls with no JavaScript at all.

If your rows kept state with `useState` (liked, expanded), that state now belongs to the cell and
starts over when the cell shows another item. Move it to `useLoomSignal`, which keeps it per item
([State per item](/docs/lists/rows#state-per-item)).
