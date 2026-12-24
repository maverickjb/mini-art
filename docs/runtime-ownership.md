# Runtime ownership and identity

**Status:** documentation of the current mini-art runtime, plus the invariants later structural commits must enforce.  
**Scope:** runtime C structures only. This document does not change allocation, resolution, native binding, or APK-visible behavior.  
**Rule:** a statement about current enforcement is made only when the cited source proves it. Required future invariants are labeled as such.

mini-art currently has five families of data:

1. DEX metadata: `DexFile`, `CodeItem`
2. Runtime class / method / field metadata: `ArtClass`, `ArtMethod`, `ArtField`
3. Managed objects: `JavaObject`, `JavaArray`
4. Execution state: `InterpreterFrame`, `ArtThread`
5. Native resources: monitors, thread peers, mapped libraries

Those families exist in the code. Their ownership is often implicit.

---

## 1. How to read the tables

For each structure:

| Column | Meaning |
| --- | --- |
| Allocated | Function that creates the storage |
| Owner | Component that is supposed to free it |
| Freed | Where that free actually happens today |
| Retained by | Other structures that keep a pointer |
| Address stable | Whether the object's address can change while it is live |
| Pointer kind | Borrowed, cached, or independently owned |

**Borrowed:** the holder does not free the target. The target must outlive the holder.  
**Cached:** a lookup table keeps a pointer so a later lookup can skip work. The cache does not own the target.  
**Independently owned:** the holder allocated the target and is responsible for freeing it.

---

## 2. Current ownership inventory

### 2.1 `Runtime`

Defined in `src/runtime/runtime.c`.

| Question | Current implementation |
| --- | --- |
| Allocated | `runtime_create()` `calloc`s the struct, then creates `heap`, `thread`, and `linker`. |
| Owner | `main()` in `src/main.c`. |
| Freed | `runtime_destroy()` frees heap methods, native entries, the linker, each `DexFile`, the thread, the heap, and the `Runtime`. |
| Retained by | `ClassLinker.runtime`, every `InterpreterFrame.runtime`, `LoadedApk.runtime`, framework natives, `ThreadLaunch.rt`. |
| Address stable | Yes. The `Runtime` object is never reallocated. `rt->dexes` itself can move on `realloc` in `runtime_register_dex()`. |
| Pointer kind | Independently owned by `main()`. Child pointers listed above are borrowed. |

`runtime_destroy()` does **not** free `JavaObject`, `JavaArray`, field arrays, or `ObjectMonitor` instances. `Runtime.application` is a borrowed pointer to an unowned object.

`runtime_register_dex()` stores an opened `DexFile` in `rt->dexes` and does not create classes. `runtime_load_dex()` registers first, then calls `class_linker_add_dex()`. If eager loading fails, the Runtime drops the last registered DEX, clears that slot, and closes it. Destroy iterates only `i < dex_count`. Stub classes upgraded during a failed load can still borrow strings from the closed DEX; that rollback path is unchanged.

### 2.2 `Heap` / `Block`

Defined in `src/runtime/heap.c`.

| Question | Current implementation |
| --- | --- |
| Allocated | `heap_create()`; each `heap_alloc()` `calloc`s one `Block` plus payload. |
| Owner | `Runtime.heap`. |
| Freed | `heap_destroy()` frees every block, then the heap. |
| Retained by | Only `Runtime.heap`. `runtime_alloc()` is the public wrapper. |
| Address stable | `Heap` yes. Each `Block` yes until `heap_destroy()`. Returned payload pointers remain valid until the heap is destroyed, because blocks are never freed individually. |
| Pointer kind | Independently owned by the heap. |

No caller in the tree uses `runtime_alloc()`. Java objects, arrays, field arrays, and monitors are allocated with `calloc` in `src/runtime/java_object.c`, not through `Heap`. The heap therefore owns none of the managed objects.

### 2.3 `DexFile` / `DexCache` / `CodeItem`

`DexFile` and nested `DexCache` are defined in `src/dex/dex_file.c`. `CodeItem` is defined in `src/dex/dex_internal.h`.

| Question | Current implementation |
| --- | --- |
| Allocated | `dex_file_open()` copies the input bytes, builds proto strings, code tables, field-value tables, nesting, and the cache. |
| Owner | `Runtime.dexes[]` after a successful `runtime_register_dex()`. `runtime_load_dex()` opens the DEX, registers it, then eagerly loads classes. |
| Freed | `dex_file_close()` from `runtime_destroy()`, or from the `runtime_load_dex()` failure paths. After registration succeeds, the Runtime owns the DEX. |
| Retained by | `Runtime.dexes`, `ArtMethod.dex` for declared methods, `LoadState.dex` during class load, interpreter code fetch, `DexCache` slots. |
| Address stable | `DexFile` yes until close. `bytes`, `protos[i]`, `code[method_idx]`, and cache arrays stay at their open-time addresses until close. `CodeItem.insns` points into `bytes`. |
| Pointer kind | `Runtime` independently owns each `DexFile`. `ArtMethod.dex` and interpreter `insns` are borrowed. Cache slots are cached pointers to `ArtMethod` / `ArtField`, not owned by the DEX file. |

Borrowed DEX strings:

- `dex_string()` returns a pointer into `DexFile.bytes`.
- `dex_file_method_at()` returns class/name pointers into `bytes` and a proto pointer into `DexFile.protos[i]`.
- `dex_file_field_at()` returns class/name/type pointers into `bytes`.
- Class visit copies those pointers into `ArtMethod.name` / `ArtMethod.proto` and `ArtField.name` / `ArtField.type`.
- DEX class descriptors stored on `ArtClass.descriptor` also point into `bytes` after load or stub upgrade.

`runtime_destroy()` currently destroys the class linker **before** closing DEX files. That order keeps borrowed DEX strings valid while classes are torn down. Nothing in the type system enforces the order.

`DexCache` is mutable runtime linking state stored inside the DEX object. `dex_cache_destroy()` frees the slot arrays only. It does not free the methods or fields those slots point at.

### 2.4 `ArtClass`

Defined in `src/runtime/class_linker.c`.

| Question | Current implementation |
| --- | --- |
| Allocated | `create_class()` `calloc`s the class. DEX load uses `on_dex_class()`. Stubs use `class_linker_ensure()`. `define_static_value()` can also create a stub. |
| Owner | `ClassLinker`, through `linker->all` and the descriptor buckets. |
| Freed | `class_linker_destroy()` frees method/field arrays, the interface pointer array, owned stub descriptors, and the class. Failed DEX add uses `rollback_to()` for classes created after the previous list head. |
| Retained by | `JavaObject.klass`, `JavaObject.represented_class`, `ArtClass.super`, `ArtField.declaring`, `ClassNode.klass`, Class mirrors. |
| Address stable | The `ArtClass` object itself is not reallocated. Its **arrays** can be replaced: `fill_methods()`, `fill_statics()`, `fill_own_instance_fields()`, `flatten_instance_fields()`, `define_static_value()`, `class_linker_define_instance()`, `link_interfaces()`. |
| Pointer kind | Linker independently owns the class. Object and field pointers to the class are borrowed. |

Descriptor lifetime is mixed:

- Stub descriptors are `strdup`'d and marked `descriptor_owned`.
- DEX descriptors are borrowed from `DexFile.bytes`.
- Stub upgrade in `on_dex_class()` frees an owned descriptor, then stores the DEX descriptor pointer. Existing `JavaObject.klass` pointers remain valid because the `ArtClass` object is reused.

`class_linker_destroy()` does not free `class_object`. That Class mirror is an unowned `JavaObject`.

`rollback_to()` frees class arrays and the class object storage, but does not free `descriptor_owned` strings and does not clear `class_object`. Rollback is a load-failure path, not a complete destructor.

`ArtClass.dex` borrows the defining `DexFile`. It is `NULL` for stubs, arrays, primitives, and native framework stubs. The class does not own or close that DEX.

`ArtClass.load_state` records whether the class definition is installed. It is independent of `init_state`. Stubs start `UNLOADED`. Primitive and array classes start `LOADED`. Eager `class_linker_add_dex()` marks DEX classes from that file `LOADED` after super linking succeeds.

`ArtClass.interfaces` stores the directly declared interface descriptors. The pointer array is owned by the class. Each descriptor is borrowed from the defining DEX. `ArtClass.interface_classes` is allocated when those interfaces are resolved, and stores the matching loaded `ArtClass *` values. Stub upgrade in `on_dex_class()` sets both `dex` and `interfaces` on the existing `ArtClass`.

`class_linker_load_class()` looks up the descriptor in `Runtime.dexes`, creates or upgrades one `ArtClass`, then recursively loads the superclass and direct interfaces. It marks the class `LOADED` only after those dependencies succeed. Field, parameter, and return types are not loaded. A missing descriptor creates no `ArtClass`. A found definition that fails to load stays in the linker as `CLASS_LOAD_ERROR` and is not returned as a loaded class. A later load of that class fails immediately.

### 2.5 `ArtMethod`

Defined in `include/art_method.h`. There are two live populations.

**Declared methods** live in `ArtClass.methods[]`, filled by `fill_methods()`.

| Question | Current implementation |
| --- | --- |
| Allocated | `calloc(method_count, sizeof(ArtMethod))` inside `fill_methods()`. |
| Owner | The declaring `ArtClass`. |
| Freed | `free(klass->methods)` on class destroy, rollback, or a later `fill_methods()` replacement. |
| Retained by | `DexCache.resolved_methods`, `InterpreterFrame.method`, framework locals, `ThreadLaunch.run`. |
| Address stable | **No**, if `fill_methods()` runs again. Stub upgrade does that. Interior pointers into the old array then dangle. |
| Pointer kind | Cached or borrowed. Callers do not own the method. |

Declared `name` / `proto` are borrowed from the DEX file. `next` is unused on declared methods.

**Heap methods** are allocated by `new_method()` and linked on `Runtime.methods`.

| Question | Current implementation |
| --- | --- |
| Allocated | `new_method()` from `bind_native_method()` or from `find_code_method()` when the class is not linked. |
| Owner | `Runtime.methods`. |
| Freed | `runtime_destroy()` walks the list and `free`s each node. Names are not separately owned; native heap methods leave `name`/`proto`/`dex` unset. |
| Retained by | `DexCache` for the first direct/static resolve of a native; otherwise usually only the current caller. |
| Address stable | Each heap node keeps its address until runtime destroy. A **new** node is allocated on every uncached native resolve. |
| Pointer kind | Runtime independently owns the node. Cache and frames borrow it. |

`runtime_resolve_method()` caches the first result in `DexCache`. `runtime_resolve_virtual()` and `runtime_resolve_interface()` cache successful results by receiver `ArtClass` and signature. `runtime_resolve_super()` does not use those caches. Cached `ArtMethod` pointers are borrowed from the declaring class. The caches are flushed when DEX loading, native registration, or late method installation can change a previous resolution.

`find_code_method()` returns a declared method only when `code_off != 0`. Abstract or native declarations fall through to native binding.

Current identity is therefore:

- one address per declared interpreted method, until the class method table is replaced
- one new address per uncached native resolve
- no declaring-class pointer on `ArtMethod`

That is not a canonical runtime identity.

### 2.6 `ArtField`

Defined in `include/art_field.h`. Fields live in arrays owned by `ArtClass`: `static_fields`, `own_instance_fields`, and flattened `instance_fields`.

| Question | Current implementation |
| --- | --- |
| Allocated | `fill_statics()`, `fill_own_instance_fields()`, `flatten_instance_fields()`, `define_static_value()`, unused `class_linker_define_instance()`. |
| Owner | The declaring or flattened `ArtClass`. |
| Freed | Class destroy / rollback / replacement of the owning array. |
| Retained by | `DexCache.resolved_fields`. Interpreter iget/iput/sget/sput use the resolved pointer for the duration of the opcode. C natives usually look up by name and do not keep the `ArtField *`. |
| Address stable | **No** across `realloc` of `static_fields` or `instance_fields`, and **no** across stub upgrade that rebuilds those arrays. Flattening copies field records into a new array, so pointers into `own_instance_fields` are not the flattened lookup results. |
| Pointer kind | Cached or borrowed. |

`ArtField.name` / `type` / `owner` are borrowed: DEX strings, `klass->descriptor`, or C string literals from `runtime_define_static_*()`.

`runtime_resolve_field()` stores the `ArtField *` in `DexCache`. `class_linker_static_value()` later checks that the pointer still lies inside `declaring->static_fields`. That check detects some stale static pointers. It does not repair the cache, and it does not apply to instance fields.

`define_static_value()` `realloc`s `static_fields`. `android_compat_init()` calls `runtime_define_static_int()` / `runtime_define_static_object()` after framework DEX load. If a static field on that class was already cached, the cached pointer can dangle after the append.

`class_linker_define_instance()` can `realloc` `instance_fields`. No caller currently uses it.

Flattened instance lookup returns `&klass->instance_fields[i]`. After the first successful flatten, `instances_flat` prevents a second flatten. Stub upgrade clears that flag through `fill_own_instance_fields()` → `clear_own_instance_fields()`.

### 2.7 `JavaObject` / `JavaArray`

Defined in `src/runtime/java_object.c`. There is no separate `JavaString` type. Strings are `Ljava/lang/String;` objects whose `value` field is a `[C` array.

| Question | Current implementation |
| --- | --- |
| Allocated | `java_object_new()` `calloc`s the object plus `field_values` and `field_set`. `java_object_new_array()` `calloc`s one `JavaArray`. Clone repeats those paths. |
| Owner | None after a successful allocation. The creating function returns the pointer and keeps no registry. |
| Freed | Only the allocation-failure path in `java_object_new()`. Successful objects, arrays, and field arrays are never freed. |
| Retained by | Interpreter registers, object fields, static `JValue`s, `ArtClass.class_object`, `ArtThread.exception`, `Runtime.application`, framework locals, JNI stub returns. |
| Address stable | Yes until process exit, because nothing frees or reallocates a live object. |
| Pointer kind | Independently allocated, then leaked. Holders treat the pointer as borrowed from an owner that does not exist. |

`JavaObject.klass` is borrowed from the class linker. `represented_class` is likewise borrowed and is meaningful for Class mirrors.

`java_object_check()` uses `magic` because some host values, notably Toast, are not `JavaObject`s.

`const-string` always allocates a new String. There is no intern table and no owner for those objects either.

### 2.8 `ObjectMonitor`

Defined in `src/runtime/java_object.c`.

| Question | Current implementation |
| --- | --- |
| Allocated | `monitor_get()` on first `java_object_monitor_enter()`. |
| Owner | Intended owner is the `JavaObject` through `object->monitor`. |
| Freed | Never, after a successful install. Failed install destroys a partially created mutex and frees the monitor. |
| Retained by | Only the object. |
| Address stable | Yes until process exit. |
| Pointer kind | Independently allocated by `monitor_get()`, stored on the object, never cleaned up. |

`pthread_mutex_destroy` / `pthread_cond_destroy` run only on the failed-install path. Runtime destroy does not walk objects, so it cannot destroy monitors.

### 2.9 `InterpreterFrame`

Defined in `src/runtime/interpreter.c`.

| Question | Current implementation |
| --- | --- |
| Allocated | Stack local in `interpreter_invoke()`. Registers are `calloc`'d for that call. |
| Owner | The C call that entered `interpreter_invoke()`. |
| Freed | `free(frame.registers)` before return. The frame itself ends with the C stack frame. |
| Retained by | Thread-local `top_frame` and `unwind_target` for the duration of the call. Nested frames point at the caller frame. |
| Address stable | The frame address is the stack address of that invoke. It is invalid after `interpreter_invoke()` returns. Register storage is stable only for the call. |
| Pointer kind | Frame independently owns `registers`. `runtime`, `method`, and `insns` are borrowed. |

`insns` points into `DexFile.bytes` through `CodeItem`. That borrow is valid only while the DEX file remains open.

Frames are `_Thread_local`. That part of execution state is already per OS thread.

### 2.10 `ArtThread`

Defined in `src/runtime/thread.c`.

| Question | Current implementation |
| --- | --- |
| Allocated | `thread_attach()` from `runtime_create()` only. |
| Owner | `Runtime.thread`. |
| Freed | `thread_detach()` from `runtime_destroy()`. The pending exception object is not freed. |
| Retained by | `Runtime` only. |
| Address stable | Yes until runtime destroy. |
| Pointer kind | Runtime independently owns the `ArtThread`. `exception` is a borrowed pointer to an unowned `JavaObject`. |

`runtime_set_pending_exception()` and `runtime_pending_exception()` always use `rt->thread`. Worker threads started in `src/framework/native/native_thread.c` call `runtime_invoke()` and do not attach an `ArtThread`. Pending exception state is therefore process-wide for a given `Runtime`, while interpreter frames are thread-local.

---

## 3. Pointer relationships that matter

```text
Runtime
  owns linker, heap, one ArtThread, DexFile[], heap ArtMethod list, NativeEntry list
  borrows application JavaObject

ClassLinker
  owns ArtClass list and ClassNode buckets

ArtClass
  owns methods[], static_fields[], static_values[], instance field arrays, interfaces[], interface_classes[]
  borrows dex, descriptor / field names / nesting / interface strings from DEX or literals
  borrows super ArtClass and interface ArtClass pointers
  borrows class_object JavaObject

ArtMethod (declared)
  interior pointer into ArtClass.methods[]
  borrows DexFile and DEX strings

ArtMethod (heap)
  owned by Runtime.methods
  usually has no dex / name / proto

ArtField
  interior pointer into an ArtClass field array
  borrows declaring ArtClass and name/type strings

DexCache
  caches ArtMethod* and ArtField*
  does not own those targets

JavaObject
  borrows ArtClass
  owns field_values / field_set only in the sense that the pointers sit on the object
  those arrays have no destructor
  owns monitor pointer, with no destructor

InterpreterFrame
  borrows Runtime, ArtMethod, DEX insns
  owns registers for one call

ArtThread
  borrows pending JavaObject exception
```

Destroy order today:

1. heap `ArtMethod` list
2. `NativeEntry` list
3. class linker, including declared methods and fields
4. DEX files, including caches and borrowed string storage
5. the single `ArtThread`
6. the unused heap
7. the `Runtime`

Managed objects and monitors are absent from that list.

---

## 4. Required future invariants

These are **not** current guarantees. They are the rules later commits must make true.

### 4.1 Every callable method has one canonical runtime identity

Required: one Java method, as seen by invoke, reflection, JNI, and later profiling, maps to one `ArtMethod` for the lifetime of its class.

Current: declared interpreted methods have one table slot. Native methods get a new heap `ArtMethod` on every uncached resolve. Direct/static resolve may cache the first native node; virtual/interface/super resolve does not.

### 4.2 An `ArtMethod` address must remain stable while referenced

Required: once `DexCache`, a frame, a thread launch, or any other runtime structure stores an `ArtMethod *`, that address remains valid and continues to denote the same method until the owner of the method is destroyed.

Current: heap method nodes are stable until runtime destroy, but they are not unique. Declared method addresses are stable only while `ArtClass.methods` is not replaced. `fill_methods()` replaces that array on stub upgrade.

### 4.3 `DexCache` must never retain pointers to invalidated method or field storage

Required: a cache slot is either empty or points at storage that will remain valid for the rest of the DEX file's life. If method or field storage is replaced, every cache that could hold the old pointer must be cleared or updated first.

Current: the cache stores interior pointers into class arrays. Those arrays can be replaced by stub upgrade, static append, or instance-field append. The cache is not cleared on those paths. Runtime destroy happens to free classes before DEX files, which avoids use-after-free during teardown only.

### 4.4 Borrowed DEX data must remain valid for the lifetime of every object referencing it

Required: any `ArtClass`, `ArtMethod`, `ArtField`, `InterpreterFrame`, or nesting pointer that refers into a `DexFile` may be used only while that `DexFile` is open. Closing a DEX file requires that no live runtime object still borrows it.

Current: destroy order closes DEX files after classes. There is no class unload. Failed `runtime_load_dex()` closes a DEX file after a partial class load rollback; upgraded stubs that already borrowed the new DEX strings are not fully described by that rollback. Borrowed pointers are raw `const char *` values with no generation or owner check.

### 4.5 Every managed object has an identifiable runtime owner

Required: every `JavaObject` and `JavaArray` is owned by a runtime heap or equivalent registry that can enumerate and destroy it. Field arrays belong to the object. No successful allocation may become unreachable from the owner while still allocated.

Current: objects are `calloc`'d and then owned by whoever happens to hold a pointer. `Heap` is not that owner. Runtime destroy cannot find them.

### 4.6 Every `ObjectMonitor` has a defined cleanup owner

Required: the same owner that destroys a `JavaObject` destroys its monitor, including `pthread_mutex_destroy` and `pthread_cond_destroy`. A monitor must not outlive its object, and an object destructor must not skip an installed monitor.

Current: the object stores the monitor pointer. Nothing destroys either one after install.

### 4.7 Each executing OS thread has its own `ArtThread` and pending exception state

Required: the main thread and every runtime worker that can execute Java code attach an `ArtThread`. Pending exception get/set uses the current thread's `ArtThread`. One thread's exception must not be visible as another thread's pending exception.

Current: interpreter frames are thread-local. `ArtThread` is not. `runtime_create()` attaches one thread, and all `runtime_pending_exception()` calls use it.

---

## 5. Current versus required

| Invariant | Current | Required later |
| --- | --- | --- |
| Canonical `ArtMethod` identity | Not enforced | One method object per callable method |
| Stable `ArtMethod` address | True only for a given heap node or an unreplaced class table | True for every referenced method |
| `DexCache` pointer validity | Not enforced across array replacement | Cache never holds invalidated storage |
| Borrowed DEX lifetime | Relies on destroy order and no unload | Explicit: DEX outlives every borrower |
| Managed object owner | None | Runtime heap or registry |
| Monitor cleanup owner | None after install | Same owner as the object |
| Per-thread `ArtThread` | One runtime-wide thread | One `ArtThread` per executing OS thread |

---

## 6. Proposed `ArtMethod` storage strategy

This section is a design choice for a later commit. It is not implemented here.

The later implementation needs all of the following:

- one canonical `ArtMethod` per callable method
- a stable address while cached or executed
- a home for framework natives that may have no DEX body
- no per-invoke allocation

### Alternative A — keep declared methods in `ArtClass.methods[]`, intern natives on the runtime

Declared methods stay in the class table. Native binds look up an existing heap method by class, name, and proto, and allocate only on the first bind.

Trade-offs:

- Smallest change from today's two populations.
- Native identity becomes canonical if the intern lookup is always used, including virtual resolve.
- Declared method addresses still move if `fill_methods()` replaces the table.
- Two storage kinds remain, so `ArtMethod` lifetime still depends on which kind it is.
- `DexCache` can still hold a declared-method interior pointer that becomes invalid on table replacement.

This is acceptable only as a temporary leak fix. It does not fully satisfy invariants 4.1–4.3.

### Alternative B — class-owned method table that includes natives, never replaced after publication

Each class owns one `ArtMethod` array. DEX methods are filled at link time. Native methods are appended or installed into that same table. After the class is published to execution, the table is not `realloc`'d or replaced.

Trade-offs:

- One owner: the class.
- Lookup stays a linear scan or can later become a class-side map.
- Interior pointers remain valid only if the table never moves. That requires either reserving native slots up front or forbidding append after publication.
- Stub upgrade must happen before any cache or frame can hold a method pointer, or the upgrade path must keep the old table alive.
- Framework methods that exist only as C bindings still need a slot on the class, including stubs.

This matches a small runtime if publication is defined as "DEX load finished and execution started." It is weaker if classes can gain natives after execution begins, which `RegisterNatives` can do.

### Alternative C — independently allocated `ArtMethod` nodes owned by the class

Each method is its own allocation. The class holds an array or list of `ArtMethod *`. Caches and frames store the node address, not an interior table pointer.

Trade-offs:

- Address stability no longer depends on table growth. `RegisterNatives` and stub upgrade can add methods without moving existing nodes.
- One extra allocation per method, and one extra pointer chase on lookup.
- Class destroy must free each node. Rollback must do the same.
- This is the usual ART shape and the most direct way to satisfy invariants 4.1 and 4.2.

### Alternative D — runtime-wide intern table keyed by class, name, and proto

All methods, declared or native, live in one runtime table. Classes store indexes or pointers into that table.

Trade-offs:

- Canonical identity is easy to define: one table entry per key.
- Class destroy and DEX unload become harder, because method lifetime is no longer nested under the class.
- The table itself must not move entries, or it must store nodes rather than an array of structs.
- This is more machinery than mini-art needs while there is no class unloading.

### Recommendation

Use **Alternative C** when method identity is actually changed: independently allocated `ArtMethod` nodes, owned by the declaring class, installed once for both DEX methods and natives.

Until that commit, do not treat Alternative A as the final architecture. If a short leak fix is required first, Alternative A may stop unbounded native allocation, but the documentation and later commits should still replace it with class-owned stable nodes.

`DexCache` should store only those stable node pointers. It should never store a pointer into a replaceable `ArtMethod` array.

Do not add a vtable, compiled entry point, or profiling fields as part of choosing storage. Those need stable method identity first; they are not required to create it.

---

## 7. Source files and functions inspected

Runtime root and lifetime:

- `src/main.c`: `main`
- `src/runtime/runtime.c`: `new_method`, `find_native`, `find_code_method`, `runtime_create`, `runtime_destroy`, `runtime_load_dex`, `runtime_register_native`, `runtime_alloc`, `bind_native_method`, `resolve_on_class`, `runtime_resolve_method`, `runtime_resolve_field`, `runtime_resolve_virtual`, `runtime_resolve_super`, `runtime_resolve_interface`, `runtime_class_object_for`, `runtime_start_application`, `runtime_set_pending_exception`, `runtime_pending_exception`, `runtime_invoke`
- `include/runtime.h`

Heap and threads:

- `src/runtime/heap.c`: `heap_create`, `heap_destroy`, `heap_alloc`
- `src/runtime/thread.c`: `thread_attach`, `thread_detach`, `thread_set_exception`, `thread_exception`
- `src/framework/native/native_thread.c`: `thread_peer`, `thread_main`, `native_thread_start`

Classes, methods, fields:

- `src/runtime/class_linker.c`: `class_linker_create`, `class_linker_destroy`, `class_linker_find`, `class_linker_ensure`, `fill_methods`, `create_class`, `fill_statics`, `fill_own_instance_fields`, `flatten_instance_fields`, `class_linker_find_instance`, `class_linker_define_instance`, `class_linker_static_value`, `define_static_value`, `insert_class`, `on_dex_class`, `rollback_to`, `class_linker_add_dex`, `attach_nesting`
- `include/class_linker.h`
- `include/art_method.h`
- `include/art_field.h`

DEX:

- `src/dex/dex_file.c`: `dex_string`, `type_descriptor`, `dex_cache_init`, `dex_cache_destroy`, `dex_file_open`, `dex_file_close`, `dex_file_resolved_method`, `dex_file_resolved_field`, `dex_file_method_at`, `dex_file_field_at`, class visit field fill
- `src/dex/dex_internal.h`
- `include/dex.h`
- `src/framework/android_compat.c`: `android_compat_init`

Objects and monitors:

- `src/runtime/java_object.c`: `java_object_new`, `java_object_new_array`, `java_object_clone`, `monitor_get`, `java_object_monitor_enter`, `java_object_monitor_exit`
- `include/java_object.h`

Interpreter:

- `src/runtime/interpreter.c`: `InterpreterFrame`, `invoke_call`, `interpreter_invoke`

Also checked that `runtime_alloc` has no callers, that `thread_attach` is called only from `runtime_create`, and that successful Java allocations have no corresponding free.

---

## 8. Unresolved ownership or lifetime questions

1. After a failed `runtime_load_dex()`, upgraded stubs can still borrow strings from the closed DEX. Rollback currently restores newly created classes, not those upgraded stubs.

2. If `on_dex_class()` upgrades a stub and a later class in the same DEX fails, `rollback_to()` keeps the upgraded class. Do any borrowed pointers or field layouts from that partial upgrade remain observable? The current CLI aborts the run after a failed load, which hides the issue rather than resolving it.

3. `define_static_value()` can append to `static_fields` after framework load. Has any `DexCache` slot already been filled for `Landroid/os/Build$VERSION;` or `Landroid/os/Build;` before that append? Startup order makes this unlikely, but the source does not forbid it.

4. Objects allocated against a stub class keep the stub's field count. If that stub is later upgraded to a DEX class with instance fields, do any such objects already exist? `android_compat_init()` creates a String after framework DEX load, which avoids the String case. Other early `runtime_ensure_class()` callers were not fully enumerated.

5. `ThreadPeer` is stored in a Java field as a raw native pointer. Who frees that peer and its mutex/condvar? `native_thread.c` frees a peer only on some setup-failure paths. Successful peers appear to follow the same unowned-object lifetime as `JavaObject`.

6. `System.loadLibrary` maps a `NativeLib` and drops the pointer after successful `JNI_OnLoad`. The mapping then survives only because nothing unmaps it. That native-resource lifetime is outside the core structures above, but it is the same class of missing owner.

7. JNI `jobject` values in the framework stub are raw `JavaObject *` pointers. There is no local or global reference table. That is acceptable only while objects are never freed or moved.

8. `class_linker_destroy()` leaves Class mirrors allocated. After destroy, those objects still point at freed `ArtClass` storage. The current process exits immediately after destroy, so this is a teardown leak rather than a live dangling use. A future reusable runtime cannot keep that behavior.

These questions should be answered before Commit 2 changes method allocation, and before any later commit frees managed objects.
