---
aside: false
---

# Text overflow

A `Text` clips to its box by default, as in React Native. With a `lineHeight` smaller than the font's natural height the glyphs are taller than the line, so the top of ascenders and the bottom of descenders are cut.

```tsx
<Text style={{fontSize: 32, lineHeight: 14, overflow: 'visible'}}>gjpqy Hgy</Text>
```

## `overflow: 'visible'`

The glyphs draw in full and overflow the line box, as they do on the web. The layout does not change: the box keeps the size and baseline `lineHeight` gives it, and only the painting grows past it. Truncation with `numberOfLines`, selection and the context menu behave as before.

On iOS the text view grows by the overflow, so a paragraph that sets a smaller `lineHeight` with `overflow: 'visible'` draws into a slightly larger transparent bitmap. Text without a smaller `lineHeight` is unaffected.

## `overflow: 'hidden'`

The text is clipped to its box. This is the default for `Text`.
