# Inflate boundary (locked)

**Status:** ownership freeze for the next Framework work.  
**Goal alignment:** AOSP-shaped split — C decodes resources; Java builds the View tree; platform only mirrors.  
mini-art implements ART + runs Framework DEX; it is not a C reimplementation of Android View.

This document is step 1 only: contract, audit, stop-adding rules, and target decoder shape.  
It does **not** implement `AttributeSet`, Java `rInflate`, or Measure/Layout.

## Ownership

| Layer | Owns | Must not own |
| --- | --- | --- |
| **C `src/apk/binary_xml.c`** (target: AOSP `ResXMLTree` / `XmlBlock` role) | Binary XML → element tags, namespaces, raw/typed attribute access; optional resource-id helpers | `new View`, `addView`, setters, LayoutParams policy, click, measure/layout |
| **C `native_inflate.c`** (temporary bridge) | Hand decoded XML to Java until Java drives inflate; shrink over time | New View business logic |
| **Java `LayoutInflater`** (target: AOSP API 28 Framework) | Tag → class, recurse children, apply attrs via View / LayoutParams APIs | Re-parsing binary XML |
| **`platform_*` / `ui_*` / `platform_sync_tree`** | Display bind after a Java View tree exists | Inflate, attr interpretation, View construction |

One sentence: **C decodes resources; Java builds the View tree; platform only mirrors.**

### Data flow (today vs target)

Today (mixed — bridge still in C):

```
APK layout bytes
  → binary_xml_views()          // decode + interprets many attrs into XmlView fields
  → native_inflate views_from_xml / create_and_bind
  → LayoutInflater.createView + applyParsedAttrs
  → platform_sync_tree
```

Target (AOSP-shaped):

```
APK layout bytes
  → C decoder (XmlBlock-like): pull events + attrs on current START_TAG
  → Java AttributeSet view of those attrs
  → Java LayoutInflater.createViewFromTag / rInflate
  → platform_sync_tree (unchanged role)
```

## Stop-adding rules (effective now)

1. **No new layout/widget semantics on `XmlView`.** Do not add fields for the next APK attr (`elevation`, `visibility`, …). New attrs wait for AttributeSet-shaped access.
2. **No new `XML_VIEW_*` kinds.** Widget class choice belongs in Java (`createView` → later AOSP `createViewFromTag`), not the parser.
3. **No new View construction in C.** Do not grow `views_from_xml` / `create_and_bind` / `fill_parsed_attrs` except to delete or thin the bridge.
4. **`platform_sync_tree` stays post-inflate only.** It reads Java fields; it must not parse XML or invent LayoutParams.

## Temporary bridge — delete targets

Keep until AttributeSet + Java-owned recurse land; do not extend.

| Symbol / area | Why it violates the boundary |
| --- | --- |
| `struct XmlView` typed fields (`layout_*`, `gravity`, `text_color`, …) | Framework attr interpretation in C |
| `XML_VIEW_TEXT` / `XML_VIEW_BUTTON` / `kind` | View-class policy in the parser |
| `binary_xml_views` name→field mapping | Same — half-built View model in decoder |
| `fill_parsed_attrs` | C fills a frozen Java bag |
| `LayoutInflater.ParsedAttrs` | Bridge schema; not `AttributeSet` |
| `applyParsedAttrs` | Temporary until attrs flow through View setters from AttributeSet |
| `create_and_bind` / `views_from_xml` / `native_inflate_xml_root` tree walk | AOSP puts this in Java `LayoutInflater` |
| Native `LayoutInflater.inflate(I, ViewGroup, Z)` whole-path body | Should become thin: open resource → Java inflate |

## Target C decoder API (design only — not implemented here)

Aim at AOSP `XmlBlock` / `ResXMLParser` responsibilities, not a prettier `ParsedAttrs`.

**Input:** compiled layout resource bytes (and later: assets/resources handle as needed).

**Output (conceptual):**

- Pull (or cursor) over elements: start tag, end tag, text if needed.
- On a start tag: element name (and namespace if present).
- Attribute list for the current tag: `(namespace, name, raw/typed value)` — index and name lookup, typed data where aapt already stored it.
- No View objects; no LayoutParams; no “this node is a Button” enum.

Java then wraps the current-tag attr cursor as **`AttributeSet`** (step 2+).  
`LayoutInflater` consumes parser + AttributeSet via **`createViewFromTag` / `rInflate`** (step 3).

Until that lands, `binary_xml_views` → `XmlView` remains the supported but **frozen** decode path.

## Next steps (out of scope here)

2. AttributeSet interface over decoded attrs (part of Java LayoutInflater work, not a standalone bag).  
3. Java `createViewFromTag` / `rInflate`; delete C tree walk and `ParsedAttrs`.  
4. Validate with non-AndroidX `app-debug` / richer layout APKs.  
5. Measure / Layout in Java — do not deepen LVGL flex as Android layout semantics.
