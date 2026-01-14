package org.weblooker.sourdough32.models;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;

@JsonIgnoreProperties(ignoreUnknown = true)
public class Temp {
    private long t;
    private float c;

    public long getT() {
        return t;
    }

    public void setT(long t) {
        this.t = t;
    }

    public float getC() {
        return c;
    }

    public void setC(float c) {
        this.c = c;
    }
}
