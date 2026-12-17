import android.bluetooth.BluetoothAdapter;
import android.content.Context;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkInfo;
import android.telephony.TelephonyManager;
import java.net.HttpURLConnection;
import java.net.URL;
import java.lang.reflect.Method;
import android.media.AudioManager;
import android.media.ToneGenerator;

/** Temporary app_process helper. Never prints subscriber identifiers or addresses. */
public class KyProbe {
    public static void main(String[] args) throws Exception {
        android.os.Looper.prepareMainLooper();
        Class<?> at = Class.forName("android.app.ActivityThread");
        Object thread = at.getMethod("systemMain").invoke(null);
        Context context = (Context) at.getMethod("getSystemContext").invoke(thread);
        String mode = args.length == 0 ? "imei-length" : args[0];
        if (mode.equals("imei-length")) {
            String id = ((TelephonyManager) context.getSystemService(Context.TELEPHONY_SERVICE)).getDeviceId();
            System.out.println("IMEI_length=" + (id == null ? 0 : id.length()));
        } else if (mode.equals("net")) {
            ConnectivityManager cm = (ConnectivityManager) context.getSystemService(Context.CONNECTIVITY_SERVICE);
            for (Network network : cm.getAllNetworks()) {
                NetworkInfo info = cm.getNetworkInfo(network);
                if (info == null || !info.isConnected()) continue;
                System.out.println("network=" + info.getTypeName() + " subtype=" + info.getSubtypeName());
                HttpURLConnection c = (HttpURLConnection) network.openConnection(new URL("https://example.com/"));
                c.setConnectTimeout(15000);
                c.setReadTimeout(15000);
                try { System.out.println("HTTPS_status=" + c.getResponseCode()); }
                finally { c.disconnect(); }
            }
        } else if (mode.equals("audio-media") || mode.equals("audio-ring")) {
            int stream = mode.equals("audio-ring") ? AudioManager.STREAM_RING : AudioManager.STREAM_MUSIC;
            AudioManager am = (AudioManager) context.getSystemService(Context.AUDIO_SERVICE);
            System.out.println("volume=" + am.getStreamVolume(stream));
            ToneGenerator tone = new ToneGenerator(stream, 50);
            System.out.println("tone_started=" + tone.startTone(ToneGenerator.TONE_DTMF_5, 2500));
            Thread.sleep(2700);
            tone.release();
        } else {
            BluetoothAdapter b = BluetoothAdapter.getDefaultAdapter();
            if (b == null) { System.out.println("adapter=missing"); return; }
            if (mode.equals("bt-on")) System.out.println("accepted=" + b.enable());
            if (mode.equals("bt-off")) System.out.println("accepted=" + b.disable());
            if (mode.equals("bt-scan")) System.out.println("accepted=" + b.startDiscovery());
            if (mode.equals("bt-cancel")) b.cancelDiscovery();
            if (mode.equals("bt-advance")) {
                Method m = b.getClass().getDeclaredMethod("notifyUserAction", boolean.class);
                m.setAccessible(true);
                m.invoke(b, true);
            }
            System.out.println("state=" + b.getState() + " discovering=" + b.isDiscovering());
        }
        System.exit(0);
    }
}
