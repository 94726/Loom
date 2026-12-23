# Accessibility and right-to-left

## Screen readers

Rows are native views, so the accessibility props on a row's views (`accessible`, `accessibilityLabel`,
`accessibilityRole` and the rest) reach assistive services as they do anywhere else in React Native. A
recycled row carries the props of the item it shows now. The list itself is a scrollable container that offers
scroll forward and scroll backward to assistive services, moving by a viewport.

On iOS, a screen reader is offered the rows on screen, in reading order; rows that scrolled away are not offered.

Give each row's main view `accessible` and a label, so a screen reader reads a row as one item.

## Right-to-left

A grid or masonry list follows the layout direction of the list: under right-to-left, including inside a view with
`direction: 'rtl'`, the first column is at the right edge. A list inside `direction: 'ltr'` stays left to right.
A horizontal list starts at the right edge when the app is in right-to-left (`I18nManager.isRTL`), and `inverted`
mirrors as in FlatList. Text and the content of a row follow the layout direction.

`paddingLeft` and `paddingRight` in `contentContainerStyle` are physical sides: they stay on the left and the
right of the screen. `paddingStart` and `paddingEnd` follow the direction.

`onScroll` reports the same horizontal offsets as a FlatList under right-to-left, on both platforms.
