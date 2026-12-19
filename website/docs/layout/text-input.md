# TextInput

A `TextInput` from `react-native` has two things Loom adds: it follows a signal or store field without
rendering, and it can filter what is typed natively. Both are opt-in; a `TextInput` without them behaves as
in React Native.

## Following a signal

Pass a signal's `.value` or a store field as `value`, and each keystroke updates the native field with no
render of the component:

```tsx
function EmailField({form}: {form: {email: string}}) {
  return <TextInput value={form.email} onChangeText={text => (form.email = text)} />;
}
```

A derived value, such as a character count or a validation message, belongs in a `Text`, which binds the
same way. Writing the signal from anywhere (a button, a reset, a response) reaches the field without a
render too. See [Forms](/docs/state/patterns#forms).

Only a `TextInput` and a `Switch` imported from `react-native` take the signal for `value`, and a
`TextInput` for `selection` (below). Every other prop, such as `placeholder`, and a `TextInput` from another
module, are read while the component renders, so the component renders again when they change
([What binds](/docs/state/reading)).

## Following a signal for the selection

`selection` takes a signal too. A cursor move the field reports, and a write to the signal, reach native
with no render:

```tsx
const selection = useLoomSignal({start: 0, end: 0});

<TextInput
  value={text.value}
  onChangeText={t => (text.value = t)}
  selection={selection.value}
  onSelectionChange={e => (selection.value = e.nativeEvent.selection)}
/>;
```

The selection stays controlled: a move that `onSelectionChange` does not write to the signal is turned back
to the signal's selection, as with a `selection` prop from React state. Writing the signal from anywhere,
such as a mention picker that moves the cursor past the inserted name, moves the native cursor without
changing the text.

## Filtering what's typed

`textCase` and `allowedCharacters` filter typed and pasted text natively, before it shows. JavaScript only
hears the result, so a controlled field never has to undo a keystroke.

```tsx
<TextInput
  value={code.value}
  onChangeText={text => (code.value = text)}
  textCase="upper"
  allowedCharacters="alphanumeric"
  maxLength={6}
/>
```

### `textCase`

`'upper'` or `'lower'`. Text changes to this case as it is typed or pasted.

### `allowedCharacters`

`'digits'`, `'letters'` or `'alphanumeric'`. Other characters are dropped. Both props work with `maxLength`
and a pasted value is filtered the same way.

A value outside these names is ignored: the text is left as typed, and a development build logs an error.

## Types

The types for `textCase` and `allowedCharacters` are opt-in: add Loom's `tsconfig.json` entry
([Prop types](/reference/build-tools#prop-types)).

The same props are listed on [Layout and text](/reference/layout#textcase).
