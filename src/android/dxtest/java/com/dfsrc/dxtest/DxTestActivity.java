package com.dfsrc.dxtest;

import org.libsdl.app.SDLActivity;

/* SDL's activity, with the libraries dxtest needs, dependencies first. */
public class DxTestActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "openxr_loader", "dxvk_d3d9", "dxvk_d3d8", "main" };
    }
}
