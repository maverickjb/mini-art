# Inflate boundary (locked)

**Status:** C decode is XmlBlock-shaped (element + raw Res_value attrs); Java owns View tree.  
**Goal alignment:** AOSP-shaped split — C decodes resources; Java builds the View tree; platform only mirrors.  
mini-art implements ART + runs Framework DEX; it is not a C reimplementation of Android View.

## Ownership

| Layer | Owns | Must not own |
| --- | --- | --- |
| **C `src/apk/binary_xml.c`** | Binary XML → element tags + raw/typed `XmlAttr` list (`value_type` / `data` / string) | `new View`, widget `kind`, LayoutParams field bags |
| **C `native_inflate.c`** | `XmlView` → `InflateNode` + `XmlAttributeSet` (dims as resource/complex; layout_width/height ints); call `inflateTree` | View construction / `addView` / dimen→px |
| **Java `LayoutInflater`** | `createViewFromTag`, `rInflate`, `applyAttributes` via `AttributeSet` | Re-parsing binary XML |
| **`platform_*` / `ui_*` / `platform_sync_tree`** | Display bind after a Java View tree exists | Inflate |

One sentence: **C decodes resources; Java builds the View tree; platform only mirrors.**

### Data flow (current)

```
APK layout bytes
  → binary_xml_views()                 // name + XmlAttr[] (Res_value)
  → native: InflateNode + XmlAttributeSet
  → LayoutInflater.inflateTree
       createViewFromTag / applyAttributes / rInflate
  → platform_sync_tree
```

## Stop-adding rules

1. **No typed layout/widget fields on `XmlView`.** New attrs appear as another `XmlAttr` automatically.
2. **No `XML_VIEW_*` kinds.** Widget class choice stays in Java `createViewFromTag`.
3. **No View construction in C.**
4. **`platform_sync_tree` stays post-inflate only.**

## Remaining migrate targets

| Area | Notes |
| --- | --- |
| Native `LayoutInflater.inflate(I,…)` | Thin further toward Java inflate(parser) |
| Pull-parser API | Optional; tree of raw attrs is enough for now |
| Color/@attr theme bags | Still AttributeSet-first; full `?attr/` next |

## Done toward AndroidX path

- Inflate ownership freeze
- `AttributeSet` + Java `createViewFromTag` / `rInflate` / `inflateTree`
- Raw attr list decoder (no XmlView layout/text field bag)
- Thin `Theme` / `TypedArray`; padding/margins/textSize via `getDimension*` (`@dimen` stays resource until Java)
- `LayoutInflater.Factory2` + `createViewFromClass` for FQCN / `androidx.*` (APK DEX)

## Next steps

1. Validate with richer non-AndroidX layouts (new attrs should “just appear” in AttributeSet).  
2. Run AndroidX DEX from the APK (do not stub AppCompat in framework).  
3. Measure / Layout in Java — do not deepen LVGL flex as Android layout semantics.  
4. Minimal AppCompat APK as an acceptance bar.
