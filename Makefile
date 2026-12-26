CC ?= cc
BUILD := build
# Upstream SDL2 submodule, pinned to release-2.32.10.
SDL_SRC := third_party/sdl2
SDL_BUILD := $(BUILD)/sdl2
SDL_LIB := $(SDL_BUILD)/libSDL2.a
# Host /usr/include describes the machine that runs cmake, not the target.
# Using it for an aarch64 build makes pthread_mutex_t 32 bytes while the
# target libc writes 48, which corrupts the heap on the first mutex.
CC_MACHINE := $(shell $(CC) -dumpmachine)
HOST_MACHINE := $(shell cc -dumpmachine)
# aarch64 X11 headers and libX11.so live here, separate from the host includes.
AARCH64_SYSROOT := $(HOME)/aarch64-sysroot
ifneq ($(CC_MACHINE),$(HOST_MACHINE))
SDL_CMAKE_FLAGS := \
	-DCMAKE_FIND_ROOT_PATH="$(AARCH64_SYSROOT);/usr/$(CC_MACHINE)" \
	-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
	-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
	-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY \
	-DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ONLY \
	-DSDL_OPENGL=OFF \
	-DSDL_OPENGLES=OFF
ifneq ($(wildcard $(AARCH64_SYSROOT)/usr/include/X11/Xlib.h),)
SDL_CMAKE_FLAGS += -DSDL_X11=ON -DHAVE_XGENERICEVENT=1 -DCMAKE_C_FLAGS=-DNO_SHARED_MEMORY
else
SDL_CMAKE_FLAGS += -DSDL_X11=OFF
endif
SDL_CMAKE_ENV := PKG_CONFIG_LIBDIR=/usr/$(CC_MACHINE)/lib/pkgconfig PKG_CONFIG_PATH=
else
SDL_CMAKE_FLAGS :=
SDL_CMAKE_ENV :=
endif
SDL_CFLAGS := -D_REENTRANT \
	-I$(SDL_BUILD)/include-config-release/SDL2 \
	-I$(SDL_BUILD)/include/SDL2 \
	-I$(SDL_BUILD)/include

CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -D_POSIX_C_SOURCE=200809L -Iinclude -Ithird_party/lvgl $(SDL_CFLAGS)
LDFLAGS := -pthread -ldl -lm

LVGL_DIR := third_party/lvgl
LVGL_SRCS := $(shell find $(LVGL_DIR)/src -name '*.c')
LVGL_CFLAGS := -std=c11 -O2 -w -D_POSIX_C_SOURCE=200809L -I$(LVGL_DIR) -Iinclude $(SDL_CFLAGS) -DLV_CONF_INCLUDE_SIMPLE

SRCS := \
	src/main.c \
	src/apk/zip_archive.c \
	src/apk/inflate.c \
	src/apk/binary_xml.c \
	src/apk/resource_table.c \
	src/dex/dex_file.c \
	src/dex/code_item.c \
	src/dex/multi_dex.c \
	src/verifier/verifier.c \
	src/runtime/runtime.c \
	src/runtime/java_object.c \
	src/runtime/class_linker.c \
	src/runtime/interpreter.c \
	src/runtime/heap.c \
	src/runtime/thread.c \
	src/runtime/jni.c \
	src/runtime/well_known_classes.c \
	src/runtime/runtime_natives.c \
	src/runtime/runtime_native_registry.c \
	src/framework/activity_thread.c \
	src/framework/android_compat.c \
	src/framework/loaded_apk.c \
	src/framework/native/native_registry.c \
	src/framework/native/native_platform.c \
	src/framework/native/native_random.c \
	src/framework/native/native_system.c \
	src/framework/native/native_thread.c \
	src/framework/native/native_activity.c \
	src/framework/native/native_inflate.c \
	src/framework/native/native_content.c \
	src/framework/native/platform_sync.c \
	src/framework/native/layout_attach.c \
	src/framework/native/native_widget.c \
	src/framework/native/native_media.c \
	src/framework/native/native_string.c \
	src/framework/native/native_math.c \
	src/platform/platform_view.c \
	src/ui/ui.c \
	src/ui/toast_view.c \
	src/abi/native_loader.c \
	src/abi/jni_onload.c

APK ?= tests/apk/Hello.apk
OBJS := $(SRCS:%.c=$(BUILD)/%.o)
LVGL_OBJS := $(LVGL_SRCS:%.c=$(BUILD)/%.o)
DEPS := $(OBJS:.o=.d)
HOST_TOOLS := $(BUILD)/host-tools
JAVA_HOME := $(shell dirname $$(dirname $$(readlink -f $$(command -v java))))
FRAMEWORK_DEX := $(BUILD)/framework-dex/classes.dex

.PHONY: all clean run

all: $(BUILD)/mini-art

run: $(BUILD)/mini-art
	$(BUILD)/mini-art run $(APK)

$(SDL_LIB): $(SDL_SRC)/CMakeLists.txt
	$(SDL_CMAKE_ENV) cmake -S $(SDL_SRC) -B $(SDL_BUILD) \
		-DCMAKE_C_COMPILER=$(CC) \
		-DSDL_SHARED=OFF \
		-DSDL_STATIC=ON \
		-DSDL_TEST=OFF \
		-DSDL_WAYLAND=OFF \
		-DCMAKE_BUILD_TYPE=Release \
		$(SDL_CMAKE_FLAGS)
	cmake --build $(SDL_BUILD) --target SDL2-static -j

$(BUILD)/mini-art: $(OBJS) $(LVGL_OBJS) $(SDL_LIB) $(BUILD)/framework_dex.o
	$(CC) -o $@ $(OBJS) $(LVGL_OBJS) $(SDL_LIB) $(BUILD)/framework_dex.o $(LDFLAGS)

$(HOST_TOOLS)/r8.jar:
	mkdir -p $(dir $@)
	curl -fsSL -o $@ https://dl.google.com/dl/android/maven2/com/android/tools/r8/8.7.18/r8-8.7.18.jar

$(HOST_TOOLS)/openjdk-21-jdk-headless.deb:
	mkdir -p $(dir $@)
	cd $(dir $@) && apt-get download openjdk-21-jdk-headless
	mv $(dir $@)openjdk-21-jdk-headless_*.deb $@

$(HOST_TOOLS)/jdk-overlay/bin/javac: $(HOST_TOOLS)/openjdk-21-jdk-headless.deb
	rm -rf $(HOST_TOOLS)/deb-root $(HOST_TOOLS)/jdk-overlay
	mkdir -p $(HOST_TOOLS)/deb-root $(HOST_TOOLS)/jdk-overlay
	dpkg-deb -x $< $(HOST_TOOLS)/deb-root
	cp -as $(JAVA_HOME)/. $(HOST_TOOLS)/jdk-overlay/
	cp -a $(HOST_TOOLS)/deb-root/usr/lib/jvm/java-21-openjdk-amd64/. $(HOST_TOOLS)/jdk-overlay/

# Android UI/app sources that depend on each other are compiled in a later pass.
FRAMEWORK_JAVA := $(shell find framework/java third_party/aosp-libcore -name '*.java' \
	! -name 'Arrays.java' ! -name 'Unsafe.java' ! -name 'Object.java' ! -name 'String.java' \
	! -name 'System.java' ! -name 'Activity.java' ! -name 'Application.java' \
	! -name 'Fragment.java' ! -name 'FragmentManager.java' ! -name 'FragmentTransaction.java' \
	! -name 'Context.java' ! -name 'ContextWrapper.java' ! -name 'ContextThemeWrapper.java' \
	! -name 'ComponentName.java' ! -name 'PackageManager.java' ! -name 'ActivityInfo.java' \
	! -name 'ApplicationInfo.java' \
	! -name 'Resources.java' ! -name 'TypedArray.java' ! -name 'R.java' ! -name 'TypedValue.java' \
	! -name 'FrameworkResources.java' \
	! -name 'Class.java' ! -name 'View.java' ! -name 'ViewGroup.java' ! -name 'SurfaceView.java' \
	! -name 'Gravity.java' ! -name 'LayoutInflater.java' ! -name 'Window.java' \
	! -name 'ViewRootImpl.java' \
	! -name 'Intent.java' \
	! -name 'AttributeSet.java' ! -name 'XmlAttributeSet.java' \
	! -name 'TextView.java' ! -name 'Button.java' ! -name 'Toast.java' ! -name 'Bundle.java' \
	! -name 'LinearLayout.java' ! -name 'FrameLayout.java' ! -name 'RelativeLayout.java' \
	! -name 'DrawableInflater.java' | sort)
# Hierarchy-only stubs (supers/interfaces) compiled into framework.dex.
HIERARCHY_JAVA := $(shell find framework/hierarchy -name '*.java' | sort)
# copyOf is compiled on its own so it does not hide the host JDK Arrays methods
# that the other libcore sources call while they are being compiled.
ARRAYS_JAVA := third_party/aosp-libcore/ojluni/src/main/java/java/util/Arrays.java
UNSAFE_JAVA := third_party/aosp-libcore/ojluni/src/main/java/sun/misc/Unsafe.java
OBJECT_JAVA := third_party/aosp-libcore/ojluni/src/main/java/java/lang/Object.java
STRING_JAVA := third_party/aosp-libcore/ojluni/src/main/java/java/lang/String.java
SYSTEM_JAVA := third_party/aosp-libcore/ojluni/src/main/java/java/lang/System.java
ACTIVITY_JAVA := framework/java/android/app/Activity.java
APPLICATION_JAVA := framework/java/android/app/Application.java
FRAGMENT_JAVA := framework/java/android/app/Fragment.java
FRAGMENT_MANAGER_JAVA := framework/java/android/app/FragmentManager.java
FRAGMENT_TRANSACTION_JAVA := framework/java/android/app/FragmentTransaction.java
CONTEXT_JAVA := framework/java/android/content/Context.java
CONTEXT_WRAPPER_JAVA := framework/java/android/content/ContextWrapper.java
CONTEXT_THEME_WRAPPER_JAVA := framework/java/android/content/ContextThemeWrapper.java
COMPONENT_NAME_JAVA := framework/java/android/content/ComponentName.java
PACKAGE_MANAGER_JAVA := framework/java/android/content/pm/PackageManager.java
ACTIVITY_INFO_JAVA := framework/java/android/content/pm/ActivityInfo.java
APPLICATION_INFO_JAVA := framework/java/android/content/pm/ApplicationInfo.java
RESOURCES_JAVA := framework/java/android/content/res/Resources.java
FRAMEWORK_RESOURCES_JAVA := framework/java/android/content/res/FrameworkResources.java
TYPED_ARRAY_JAVA := framework/java/android/content/res/TypedArray.java
R_JAVA := framework/java/android/R.java
TYPED_VALUE_JAVA := framework/java/android/util/TypedValue.java
CONFIGURATION_JAVA := framework/java/android/content/res/Configuration.java
CLASS_JAVA := framework/java/java/lang/Class.java
VIEW_JAVA := framework/java/android/view/View.java
VIEW_GROUP_JAVA := framework/java/android/view/ViewGroup.java
SURFACE_VIEW_JAVA := framework/java/android/view/SurfaceView.java
GRAVITY_JAVA := framework/java/android/view/Gravity.java
LAYOUT_INFLATER_JAVA := framework/java/android/view/LayoutInflater.java
DRAWABLE_INFLATER_JAVA := framework/java/android/graphics/drawable/DrawableInflater.java
WINDOW_JAVA := framework/java/android/view/Window.java
VIEW_ROOT_JAVA := framework/java/android/view/ViewRootImpl.java
INTENT_JAVA := framework/java/android/content/Intent.java
ATTRIBUTE_SET_JAVA := framework/java/android/util/AttributeSet.java
XML_ATTRIBUTE_SET_JAVA := framework/java/android/util/XmlAttributeSet.java
TEXTVIEW_JAVA := framework/java/android/widget/TextView.java
BUTTON_JAVA := framework/java/android/widget/Button.java
LINEAR_LAYOUT_JAVA := framework/java/android/widget/LinearLayout.java
FRAME_LAYOUT_JAVA := framework/java/android/widget/FrameLayout.java
RELATIVE_LAYOUT_JAVA := framework/java/android/widget/RelativeLayout.java
TOAST_JAVA := framework/java/android/widget/Toast.java
BUNDLE_JAVA := framework/java/android/os/Bundle.java
PARCELABLE_JAVA := framework/java/android/os/Parcelable.java

$(FRAMEWORK_DEX): $(FRAMEWORK_JAVA) $(HIERARCHY_JAVA) $(ARRAYS_JAVA) $(UNSAFE_JAVA) $(OBJECT_JAVA) $(STRING_JAVA) $(SYSTEM_JAVA) $(ACTIVITY_JAVA) $(APPLICATION_JAVA) $(FRAGMENT_JAVA) $(FRAGMENT_MANAGER_JAVA) $(FRAGMENT_TRANSACTION_JAVA) $(CONTEXT_JAVA) $(CONTEXT_WRAPPER_JAVA) $(CONTEXT_THEME_WRAPPER_JAVA) $(COMPONENT_NAME_JAVA) $(PACKAGE_MANAGER_JAVA) $(ACTIVITY_INFO_JAVA) $(APPLICATION_INFO_JAVA) $(RESOURCES_JAVA) $(FRAMEWORK_RESOURCES_JAVA) $(TYPED_ARRAY_JAVA) $(R_JAVA) $(TYPED_VALUE_JAVA) $(CONFIGURATION_JAVA) $(CLASS_JAVA) $(VIEW_JAVA) $(VIEW_GROUP_JAVA) $(SURFACE_VIEW_JAVA) $(GRAVITY_JAVA) $(LAYOUT_INFLATER_JAVA) $(DRAWABLE_INFLATER_JAVA) $(WINDOW_JAVA) $(VIEW_ROOT_JAVA) $(INTENT_JAVA) $(ATTRIBUTE_SET_JAVA) $(XML_ATTRIBUTE_SET_JAVA) $(TEXTVIEW_JAVA) $(BUTTON_JAVA) $(LINEAR_LAYOUT_JAVA) $(FRAME_LAYOUT_JAVA) $(RELATIVE_LAYOUT_JAVA) $(TOAST_JAVA) $(BUNDLE_JAVA) $(PARCELABLE_JAVA) $(HOST_TOOLS)/jdk-overlay/bin/javac $(HOST_TOOLS)/r8.jar
	rm -rf $(BUILD)/framework-classes $(BUILD)/aosp-javac $(BUILD)/javac-stubs $(BUILD)/lang-classes
	mkdir -p $(BUILD)/framework-classes $(BUILD)/aosp-javac/java/lang $(BUILD)/aosp-javac/sun/misc \
		$(BUILD)/javac-stubs/src/dalvik/system $(BUILD)/javac-stubs/src/sun/reflect \
		$(BUILD)/javac-stubs/src/libcore/util $(BUILD)/javac-stubs/src/libcore/io \
		$(BUILD)/javac-stubs/src/libcore/icu $(BUILD)/javac-stubs/src/android/system \
		$(BUILD)/javac-stubs/src/sun/security/util $(BUILD)/javac-stubs/src/java/lang \
		$(BUILD)/javac-stubs/src/android/content $(BUILD)/javac-stubs/src/android/app $(dir $@)
	printf '%s\n' 'package dalvik.system;' 'public final class VMRuntime {' \
		'public static VMRuntime getRuntime() { return null; }' \
		'public int getTargetSdkVersion() { return 28; }' \
		'public String bootClassPath() { return ""; }' \
		'public String classPath() { return ""; }' \
		'public String vmVersion() { return ""; }' \
		'public String[] properties() { return new String[0]; }' \
		'}' > $(BUILD)/javac-stubs/src/dalvik/system/VMRuntime.java
	printf '%s\n' 'package sun.reflect;' 'import java.lang.annotation.ElementType;' \
		'import java.lang.annotation.Retention;' 'import java.lang.annotation.RetentionPolicy;' \
		'import java.lang.annotation.Target;' '@Retention(RetentionPolicy.RUNTIME)' \
		'@Target(ElementType.METHOD)' 'public @interface CallerSensitive {}' \
		> $(BUILD)/javac-stubs/src/sun/reflect/CallerSensitive.java
	printf '%s\n' 'package libcore.util;' 'public final class CharsetUtils {' \
		'public static byte[] toUtf8Bytes(String s, int off, int len) { return null; }' \
		'public static byte[] toIsoLatin1Bytes(String s, int off, int len) { return null; }' \
		'public static byte[] toAsciiBytes(String s, int off, int len) { return null; }' \
		'public static byte[] toBigEndianUtf16Bytes(String s, int off, int len) { return null; }' \
		'}' > $(BUILD)/javac-stubs/src/libcore/util/CharsetUtils.java
	printf '%s\n' 'package libcore.util;' 'public final class TimeZoneDataFiles {' \
		'public static String generateIcuDataPath() { return null; }' \
		'}' > $(BUILD)/javac-stubs/src/libcore/util/TimeZoneDataFiles.java
	printf '%s\n' 'package libcore.icu;' 'public final class ICU {' \
		'public static String getIcuVersion() { return null; }' \
		'public static String getUnicodeVersion() { return null; }' \
		'public static String getCldrVersion() { return null; }' \
		'}' > $(BUILD)/javac-stubs/src/libcore/icu/ICU.java
	printf '%s\n' 'package android.system;' 'public final class ErrnoException extends Exception {' \
		'public ErrnoException(String functionName, int errno) {}' \
		'}' > $(BUILD)/javac-stubs/src/android/system/ErrnoException.java
	printf '%s\n' 'package android.system;' 'public final class StructPasswd {' \
		'public String pw_name;' 'public String pw_dir;' \
		'}' > $(BUILD)/javac-stubs/src/android/system/StructPasswd.java
	printf '%s\n' 'package android.system;' 'public final class StructUtsname {' \
		'public String sysname;' 'public String release;' 'public String machine;' \
		'}' > $(BUILD)/javac-stubs/src/android/system/StructUtsname.java
	printf '%s\n' 'package libcore.io;' 'import android.system.ErrnoException;' \
		'import android.system.StructPasswd;' 'import android.system.StructUtsname;' \
		'public final class Libcore {' 'public static final Os os = null;' \
		'public static final class Os {' \
		'public StructPasswd getpwuid(int uid) throws ErrnoException { return null; }' \
		'public int getuid() { return 0; }' 'public StructUtsname uname() { return null; }' \
		'public String getenv(String name) { return null; }' '}' '}' \
		> $(BUILD)/javac-stubs/src/libcore/io/Libcore.java
	printf '%s\n' 'package sun.security.util;' 'public final class SecurityConstants {' \
		'public static final String PROPERTY_WRITE_ACTION = "write";' \
		'}' > $(BUILD)/javac-stubs/src/sun/security/util/SecurityConstants.java
	printf '%s\n' 'package java.lang;' 'abstract class AbstractStringBuilder implements CharSequence {' \
		'char[] getValue() { return null; }' 'public int length() { return 0; }' \
		'public char charAt(int index) { return 0; }' \
		'public CharSequence subSequence(int start, int end) { return null; }' \
		'public String toString() { return null; }' '}' \
		> $(BUILD)/javac-stubs/src/java/lang/AbstractStringBuilder.java
	printf '%s\n' 'package java.lang;' 'final class StringFactory {' \
		'static String newStringFromChars(char[] data) { return null; }' \
		'static String newStringFromChars(char[] data, int offset, int count) { return null; }' \
		'static String newStringFromChars(int offset, int count, char[] data) { return null; }' \
		'}' > $(BUILD)/javac-stubs/src/java/lang/StringFactory.java
	printf '%s\n' 'package java.lang;' \
		'class StringIndexOutOfBoundsException extends IndexOutOfBoundsException {' \
		'StringIndexOutOfBoundsException() {}' \
		'StringIndexOutOfBoundsException(int index) {}' \
		'StringIndexOutOfBoundsException(String s) {}' \
		'StringIndexOutOfBoundsException(String s, int index) {}' \
		'StringIndexOutOfBoundsException(String s, int begin, int end) {}' '}' \
		> $(BUILD)/javac-stubs/src/java/lang/StringIndexOutOfBoundsException.java
	printf '%s\n' 'package java.lang;' 'import java.util.Locale;' 'final class CaseMapper {' \
		'static String toLowerCase(Locale locale, String s) { return s; }' \
		'static String toUpperCase(Locale locale, String s, int length) { return s; }' \
		'}' > $(BUILD)/javac-stubs/src/java/lang/CaseMapper.java
	printf '%s\n' 'package java.lang;' 'final class AndroidHardcodedSystemProperties {' \
		'static final String[][] STATIC_PROPERTIES = {};' \
		'}' > $(BUILD)/javac-stubs/src/java/lang/AndroidHardcodedSystemProperties.java
	$(HOST_TOOLS)/jdk-overlay/bin/javac -Xlint:-options -source 8 -target 8 \
		-d $(BUILD)/javac-stubs $(BUILD)/javac-stubs/src/dalvik/system/VMRuntime.java \
		$(BUILD)/javac-stubs/src/sun/reflect/CallerSensitive.java \
		$(BUILD)/javac-stubs/src/libcore/util/CharsetUtils.java \
		$(BUILD)/javac-stubs/src/libcore/util/TimeZoneDataFiles.java \
		$(BUILD)/javac-stubs/src/libcore/icu/ICU.java \
		$(BUILD)/javac-stubs/src/android/system/ErrnoException.java \
		$(BUILD)/javac-stubs/src/android/system/StructPasswd.java \
		$(BUILD)/javac-stubs/src/android/system/StructUtsname.java \
		$(BUILD)/javac-stubs/src/libcore/io/Libcore.java \
		$(BUILD)/javac-stubs/src/sun/security/util/SecurityConstants.java
	$(HOST_TOOLS)/jdk-overlay/bin/javac -Xlint:-options -source 8 -target 8 \
		-cp $(BUILD)/javac-stubs -d $(BUILD)/framework-classes $(FRAMEWORK_JAVA)
	$(HOST_TOOLS)/jdk-overlay/bin/javac -Xlint:-options -source 8 -target 8 \
		-d $(BUILD)/framework-classes $(ARRAYS_JAVA)
	sed -e 's/return field.getOffset();/return 0;/' \
	    -e 's/Thread.currentThread().parkUntil\$$(time);/throw new UnsupportedOperationException();/' \
	    -e 's/Thread.currentThread().parkFor\$$(time);/throw new UnsupportedOperationException();/' \
	    -e 's/((Thread) obj).unpark\$$();/throw new UnsupportedOperationException();/' \
	    $(UNSAFE_JAVA) > $(BUILD)/aosp-javac/sun/misc/Unsafe.java
	$(HOST_TOOLS)/jdk-overlay/bin/javac -Xlint:-options -source 8 -target 8 \
		-cp $(BUILD)/framework-classes \
		-d $(BUILD)/framework-classes $(BUILD)/aosp-javac/sun/misc/Unsafe.java
	sed -e 's/Charset.forNameUEE(charsetName)/Charset.forName(charsetName)/' \
	    -e 's/Pattern.fastSplit(regex, this, limit)/null/' \
	    -e 's|// private final char value\[\];|private char[] value;|' \
	    $(STRING_JAVA) > $(BUILD)/aosp-javac/java/lang/String.java
	sed -e 's/cons = Console.console();/cons = null;/' \
	    -e 's/Runtime.runFinalizersOnExit(value);/Runtime.getRuntime().runFinalization();/' \
	    -e 's/Runtime.getRuntime().load0(VMStack.getStackClass1(), filename);/Runtime.getRuntime().load(filename);/' \
	    -e 's/Runtime.getRuntime().loadLibrary0(VMStack.getCallingClassLoader(), libname);/Runtime.getRuntime().loadLibrary(libname);/' \
	    -e '/import dalvik.system.VMStack;/d' \
	    -e '/sun.misc.Version.initSystemProperties();/d' \
	    -e '/sun.misc.VM.initializeOSEnvironment();/d' \
	    -e '/sun.misc.VM.booted();/d' \
	    $(SYSTEM_JAVA) > $(BUILD)/aosp-javac/java/lang/System.java
	# ART stores the Class pointer in shadow$_klass_; mini-art keeps it on the
	# host object, so getClass stays a native.
	sed -e 's/public final Class<?> getClass() {/public final native Class<?> getClass(); private Class<?> unusedGetClass() {/' \
	    $(OBJECT_JAVA) > $(BUILD)/aosp-javac/java/lang/Object.java
	$(HOST_TOOLS)/jdk-overlay/bin/javac -Xlint:-options -source 8 -target 8 \
		-cp $(BUILD)/framework-classes:$(BUILD)/javac-stubs -d $(BUILD)/lang-classes \
		$(BUILD)/javac-stubs/src/java/lang/AbstractStringBuilder.java \
		$(BUILD)/javac-stubs/src/java/lang/StringFactory.java \
		$(BUILD)/javac-stubs/src/java/lang/StringIndexOutOfBoundsException.java \
		$(BUILD)/javac-stubs/src/java/lang/CaseMapper.java \
		$(BUILD)/javac-stubs/src/java/lang/AndroidHardcodedSystemProperties.java \
		$(BUILD)/aosp-javac/java/lang/Object.java $(BUILD)/aosp-javac/java/lang/String.java \
		$(BUILD)/aosp-javac/java/lang/System.java
	mkdir -p $(BUILD)/framework-classes/java/lang $(BUILD)/framework-classes/android/app \
		$(BUILD)/framework-classes/android/content $(BUILD)/framework-classes/android/content/res \
		$(BUILD)/framework-classes/android/view \
		$(BUILD)/framework-classes/android/widget $(BUILD)/framework-classes/android/os \
		$(BUILD)/javac-stubs/src/android/os
	cp $(BUILD)/lang-classes/java/lang/Object.class $(BUILD)/lang-classes/java/lang/String.class \
		$(BUILD)/lang-classes/java/lang/System.class $(BUILD)/framework-classes/java/lang/
	$(HOST_TOOLS)/jdk-overlay/bin/javac -Xlint:-options -source 8 -target 8 \
		-d $(BUILD)/framework-classes $(HIERARCHY_JAVA)
	$(HOST_TOOLS)/jdk-overlay/bin/javac -Xlint:-options -source 8 -target 8 \
		-cp $(BUILD)/framework-classes -d $(BUILD)/javac-stubs \
		$(R_JAVA) \
		$(TYPED_VALUE_JAVA) \
		$(CONFIGURATION_JAVA) \
		$(TYPED_ARRAY_JAVA) \
		$(FRAMEWORK_RESOURCES_JAVA) \
		$(RESOURCES_JAVA) \
		$(CONTEXT_JAVA) \
		$(CONTEXT_WRAPPER_JAVA) \
		$(CONTEXT_THEME_WRAPPER_JAVA) \
		$(INTENT_JAVA) \
		$(COMPONENT_NAME_JAVA) \
		$(PACKAGE_MANAGER_JAVA) \
		$(ACTIVITY_INFO_JAVA) \
		$(APPLICATION_INFO_JAVA) \
		$(APPLICATION_JAVA) \
		$(FRAGMENT_JAVA) \
		$(FRAGMENT_MANAGER_JAVA) \
		$(FRAGMENT_TRANSACTION_JAVA) \
		$(ACTIVITY_JAVA) \
		$(VIEW_JAVA) \
		$(VIEW_GROUP_JAVA) \
		$(SURFACE_VIEW_JAVA) \
		$(GRAVITY_JAVA) \
		$(ATTRIBUTE_SET_JAVA) \
		$(XML_ATTRIBUTE_SET_JAVA) \
		$(LAYOUT_INFLATER_JAVA) \
		$(DRAWABLE_INFLATER_JAVA) \
		$(WINDOW_JAVA) \
		$(VIEW_ROOT_JAVA) \
		$(TEXTVIEW_JAVA) \
		$(BUTTON_JAVA) \
		$(LINEAR_LAYOUT_JAVA) \
		$(FRAME_LAYOUT_JAVA) \
		$(RELATIVE_LAYOUT_JAVA) \
		$(TOAST_JAVA) \
		$(PARCELABLE_JAVA) \
		$(BUNDLE_JAVA)
	cp $(BUILD)/javac-stubs/android/app/Activity.class \
		$(BUILD)/javac-stubs/android/app/Activity\$$NonConfigurationInstances.class \
		$(BUILD)/javac-stubs/android/app/Application.class \
		$(BUILD)/javac-stubs/android/app/Fragment.class \
		$(BUILD)/javac-stubs/android/app/FragmentManager.class \
		$(BUILD)/javac-stubs/android/app/FragmentTransaction.class \
		$(BUILD)/framework-classes/android/app/
	mkdir -p $(BUILD)/framework-classes/android/content/res $(BUILD)/framework-classes/android
	cp $(BUILD)/javac-stubs/android/R.class \
		$(BUILD)/javac-stubs/android/R\$$attr.class \
		$(BUILD)/javac-stubs/android/R\$$styleable.class \
		$(BUILD)/framework-classes/android/
	mkdir -p $(BUILD)/framework-classes/android/content/pm
	cp $(BUILD)/javac-stubs/android/content/Context.class \
		$(BUILD)/javac-stubs/android/content/ContextWrapper.class \
		$(BUILD)/javac-stubs/android/content/ContextThemeWrapper.class \
		$(BUILD)/javac-stubs/android/content/ComponentName.class \
		$(BUILD)/javac-stubs/android/content/Intent.class \
		$(BUILD)/framework-classes/android/content/
	cp $(BUILD)/javac-stubs/android/content/pm/PackageManager.class \
		$(BUILD)/javac-stubs/android/content/pm/PackageManager\$$NameNotFoundException.class \
		$(BUILD)/javac-stubs/android/content/pm/ActivityInfo.class \
		$(BUILD)/javac-stubs/android/content/pm/ApplicationInfo.class \
		$(BUILD)/framework-classes/android/content/pm/
	cp $(BUILD)/javac-stubs/android/content/res/Resources.class \
		$(BUILD)/javac-stubs/android/content/res/Resources\$$Theme.class \
		$(BUILD)/javac-stubs/android/content/res/FrameworkResources.class \
		$(BUILD)/javac-stubs/android/content/res/TypedArray.class \
		$(BUILD)/javac-stubs/android/content/res/Configuration.class \
		$(BUILD)/framework-classes/android/content/res/
	cp $(BUILD)/javac-stubs/android/view/View.class \
		$(BUILD)/javac-stubs/android/view/View\$$OnClickListener.class \
		$(BUILD)/javac-stubs/android/view/View\$$MeasureSpec.class \
		$(BUILD)/javac-stubs/android/view/Window.class \
		$(BUILD)/javac-stubs/android/view/ViewGroup.class \
		$(BUILD)/javac-stubs/android/view/ViewGroup\$$LayoutParams.class \
		$(BUILD)/javac-stubs/android/view/ViewGroup\$$MarginLayoutParams.class \
		$(BUILD)/javac-stubs/android/view/SurfaceView.class \
		$(BUILD)/javac-stubs/android/view/Gravity.class \
		$(BUILD)/javac-stubs/android/view/LayoutInflater.class \
		$(BUILD)/javac-stubs/android/view/LayoutInflater\$$InflateNode.class \
		$(BUILD)/javac-stubs/android/view/LayoutInflater\$$Factory.class \
		$(BUILD)/javac-stubs/android/view/LayoutInflater\$$Factory2.class \
		$(BUILD)/javac-stubs/android/view/ViewRootImpl.class \
		$(BUILD)/framework-classes/android/view/
	mkdir -p $(BUILD)/framework-classes/android/graphics/drawable
	cp $(BUILD)/javac-stubs/android/graphics/drawable/DrawableInflater.class \
		$(BUILD)/framework-classes/android/graphics/drawable/
	mkdir -p $(BUILD)/framework-classes/android/util
	cp $(BUILD)/javac-stubs/android/util/AttributeSet.class \
		$(BUILD)/javac-stubs/android/util/XmlAttributeSet.class \
		$(BUILD)/javac-stubs/android/util/TypedValue.class \
		$(BUILD)/framework-classes/android/util/
	cp $(BUILD)/javac-stubs/android/widget/TextView.class \
		$(BUILD)/javac-stubs/android/widget/Button.class \
		$(BUILD)/javac-stubs/android/widget/LinearLayout.class \
		$(BUILD)/javac-stubs/android/widget/LinearLayout\$$LayoutParams.class \
		$(BUILD)/javac-stubs/android/widget/FrameLayout.class \
		$(BUILD)/javac-stubs/android/widget/FrameLayout\$$LayoutParams.class \
		$(BUILD)/javac-stubs/android/widget/RelativeLayout.class \
		$(BUILD)/javac-stubs/android/widget/Toast.class \
		$(BUILD)/framework-classes/android/widget/
	cp $(BUILD)/javac-stubs/android/os/Bundle.class $(BUILD)/javac-stubs/android/os/Parcelable.class \
		$(BUILD)/framework-classes/android/os/
	$(HOST_TOOLS)/jdk-overlay/bin/javac -Xlint:-options -source 8 -target 8 \
		-d $(BUILD)/framework-classes $(CLASS_JAVA)
	set -- $$(find $(BUILD)/framework-classes -name '*.class'); \
	java -cp $(HOST_TOOLS)/r8.jar com.android.tools.r8.D8 --min-api 24 --output $(dir $@) "$$@"

$(BUILD)/framework_dex.c: $(FRAMEWORK_DEX)
	xxd -i -n framework_dex $< > $@

$(BUILD)/framework_dex.o: $(BUILD)/framework_dex.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/%.o: %.c $(SDL_LIB)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/$(LVGL_DIR)/%.o: $(LVGL_DIR)/%.c include/lv_conf.h $(SDL_LIB)
	@mkdir -p $(dir $@)
	$(CC) $(LVGL_CFLAGS) -c -o $@ $<

-include $(DEPS)

clean:
	rm -rf $(BUILD)
