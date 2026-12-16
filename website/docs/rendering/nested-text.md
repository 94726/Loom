---
aside: false
---

# Nested text decoration

A `Text` inside a `Text` takes a border, rounded corners and horizontal padding on its own background, so inline code, tags and mentions draw as a chip within the line.

```tsx
<Text>
  Run{' '}
  <Text
    style={{
      backgroundColor: '#E8EAF0',
      borderRadius: 6,
      borderWidth: 1,
      borderColor: '#9AA1B5',
      paddingHorizontal: 4,
    }}>
    npm install
  </Text>
</Text>
```

### `borderRadius`

Rounds the background of the span. `borderTopLeftRadius`, `borderTopRightRadius`, `borderBottomLeftRadius` and `borderBottomRightRadius` set each corner; `borderRadius` is the value for the corners left unset. When a span wraps onto several lines, only the outer corners are rounded: the left ones on the first line and the right ones on the last.

### `borderWidth`

Strokes the background of the span. `borderTopWidth`, `borderRightWidth`, `borderBottomWidth` and `borderLeftWidth` set each side, with `borderColor` and the per-side `borderTopColor`, `borderRightColor`, `borderBottomColor` and `borderLeftColor`.

### `paddingHorizontal`

Space between the border and the text on the left and right of a span that draws a border or rounded corners. `paddingLeft` and `paddingRight` set each side. The line is measured with the space, so the border is not clipped at the end of the paragraph.

The span's `':pressed'` and `':hovered'` styles can set any of them; see [Interaction states](/docs/motion/interaction-states).
