package com.andy.whitelight;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import android.view.KeyEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.Toast;

/**
 * 纯白补光屏：全屏纯白 + 屏幕常亮 + 隐藏系统栏。
 *
 * 遥控器按键：
 *   上 / 下    调亮度
 *   左 / 右    调色温（纯白 → 自然白 → 暖白 → 冷白）
 *   OK / 确定  复位为纯白 100%
 *   返回       退出
 */
public class MainActivity extends Activity {

    /** 亮度档位：直接按比例压暗画面，不依赖盒子的系统调光 */
    private static final float[] LEVELS = {
            1.00f, 0.92f, 0.85f, 0.78f, 0.70f, 0.62f, 0.54f, 0.46f, 0.38f, 0.30f
    };
    /** 色温档位 */
    private static final int[] TEMPS = {
            Color.WHITE, 0xFFFFF9F0, 0xFFFFF1DE, 0xFFF3F7FF
    };
    private static final String[] TEMP_NAMES = {"纯白", "自然白", "暖白", "冷白"};

    private View screen;
    private int level = 0;
    private int temp = 0;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        screen = new View(this);
        setContentView(screen);
        hideSystemBars();
        render(false);
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            hideSystemBars();
        }
    }

    private void hideSystemBars() {
        getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                        | View.SYSTEM_UI_FLAG_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                        | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                        | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                        | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
    }

    private void render(boolean feedback) {
        int base = TEMPS[temp];
        float f = LEVELS[level];
        int color = Color.rgb(
                Math.round(Color.red(base) * f),
                Math.round(Color.green(base) * f),
                Math.round(Color.blue(base) * f));
        screen.setBackgroundColor(color);

        WindowManager.LayoutParams lp = getWindow().getAttributes();
        lp.screenBrightness = f;
        getWindow().setAttributes(lp);

        if (feedback) {
            Toast.makeText(this, TEMP_NAMES[temp] + " · " + Math.round(f * 100) + "%",
                    Toast.LENGTH_SHORT).show();
        }
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        switch (keyCode) {
            case KeyEvent.KEYCODE_DPAD_UP:
                if (level == 0) return true;
                level--;
                render(true);
                return true;
            case KeyEvent.KEYCODE_DPAD_DOWN:
                if (level == LEVELS.length - 1) return true;
                level++;
                render(true);
                return true;
            case KeyEvent.KEYCODE_DPAD_LEFT:
                temp = (temp + TEMPS.length - 1) % TEMPS.length;
                render(true);
                return true;
            case KeyEvent.KEYCODE_DPAD_RIGHT:
                temp = (temp + 1) % TEMPS.length;
                render(true);
                return true;
            case KeyEvent.KEYCODE_DPAD_CENTER:
            case KeyEvent.KEYCODE_ENTER:
                level = 0;
                temp = 0;
                render(true);
                return true;
            case KeyEvent.KEYCODE_BACK:
            case KeyEvent.KEYCODE_ESCAPE:
                finish();
                return true;
            default:
                return super.onKeyDown(keyCode, event);
        }
    }
}
