package org.weblooker.sourdough32.models;

import com.fasterxml.jackson.annotation.JsonIgnoreProperties;
import com.fasterxml.jackson.annotation.JsonProperty;

import java.util.List;

@JsonIgnoreProperties(ignoreUnknown = true)
public class TempHistory {
    private List<Temp> temp;
    @JsonProperty("start_index")
    private int startIndex;

    public List<Temp> getTemp() {
        return temp;
    }

    public void setTemp(List<Temp> temp) {
        this.temp = temp;
    }

    public int getStartIndex() {
        return startIndex;
    }

    public void setStartIndex(int startIndex) {
        this.startIndex = startIndex;
    }
}
