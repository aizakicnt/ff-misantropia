package com.misantropia.ff;
import java.io.DataOutputStream;
import java.io.IOException;

public final class RootShell {
    private static Process su;
    private static DataOutputStream out;

    public static synchronized boolean acquire() {
        if (su != null) return true;
        try {
            su = Runtime.getRuntime().exec("su");
            out = new DataOutputStream(su.getOutputStream());
            exec("id");
            return true;
        } catch (IOException e) { return false; }
    }

    public static synchronized void exec(String cmd) {
        try { if (out != null) { out.writeBytes(cmd + "\n"); out.flush(); } } catch (IOException ignored) {}
    }

    public static synchronized void release() {
        try { if (out != null) out.writeBytes("exit\n"); out.flush(); } catch (IOException ignored) {}
        if (su != null) su.destroy();
        su = null; out = null;
    }
}
