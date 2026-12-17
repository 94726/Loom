# Line spacing

`lineSpacing` adds space between the lines of a `Text`, without changing the line height. It is a text style, typed in `react-native-loom/props`:

```tsx
import 'react-native-loom/props';

<Text style={{fontSize: 16, lineSpacing: 8}}>
  A paragraph that wraps onto several lines.
</Text>
```

### `lineSpacing`

The space in points between one line and the next. The last line has none, so a single line is not taller, and a paragraph of three lines is two spacings taller. It scales with the font size like `lineHeight` when font scaling is on.

With `lineHeight` set, each line keeps its line height and the spacing goes between them. A nested `Text` inherits `lineSpacing` from the text around it, and a nested value applies to the lines of that span.
