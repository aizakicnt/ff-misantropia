package com.misantropia.ff;

public final class CheatBridge {
    static { System.loadLibrary("misantropia"); }
    public static native boolean start(String packageName, int pid);
    public static native void stop();
    public static native void setAimbot(boolean on, int fovPx, int smooth);
    public static native void setEsp(boolean on, boolean box, boolean name, boolean hp, boolean dist);
    public static native void setWallhack(boolean on);
    public static native void setUnlock(boolean on);
    public static native void registerCanvas(Object espCanvas);
}
