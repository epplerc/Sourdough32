/*
 * Copyright 2025 Christian Eppler
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

package org.weblooker.sourdough32.activities;

import static android.util.Log.INFO;
import static com.github.mikephil.charting.components.LimitLine.LimitLabelPosition.LEFT_BOTTOM;

import android.Manifest;
import android.content.BroadcastReceiver;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.ServiceConnection;
import android.content.pm.PackageManager;
import android.os.Build;
import android.os.Bundle;
import android.os.IBinder;
import android.util.Log;
import android.view.View;
import android.view.WindowManager;
import android.widget.TextView;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AppCompatActivity;
import androidx.core.content.ContextCompat;

import com.fasterxml.jackson.databind.ObjectMapper;
import com.github.mikephil.charting.charts.LineChart;
import com.github.mikephil.charting.components.LimitLine;
import com.github.mikephil.charting.data.Entry;
import com.github.mikephil.charting.data.LineData;
import com.github.mikephil.charting.data.LineDataSet;
import com.github.mikephil.charting.formatter.ValueFormatter;

import org.weblooker.sourdough32.R;
import org.weblooker.sourdough32.models.Temp;
import org.weblooker.sourdough32.models.TempHistory;
import org.weblooker.sourdough32.services.ConnectionService;
import org.weblooker.sourdough32.utils.MyValueFormatter;
import org.weblooker.sourdough32.utils.UiUtil;

import java.io.IOException;
import java.math.BigDecimal;
import java.math.RoundingMode;
import java.util.ArrayList;

public class MainActivity extends AppCompatActivity {

    public static final int PERMISSION_REQUEST_CODE = 102;
    private ConnectionService mConnectionService;
    private boolean mConnectionServiceBound = false;
    private MyBroadcastReceiver receiver = null;

    // Diagramm

    private LineChart lineChart;

    private class MyBroadcastReceiver extends BroadcastReceiver {

        @Override
        public void onReceive(Context context, Intent intent) {
            String value;

            Log.println(INFO, "MainActivity", "onReceive" + intent.getStringExtra("type"));

            if (ConnectionService.TEMP_ACTUAL_UUID.equals(intent.getStringExtra("type"))) {
                value = intent.getStringExtra("value");
                TextView textView = findViewById(R.id.Weight);
                textView.setText(getString(R.string.temperature_format, value));
            }
            if (ConnectionService.TEMP_TARGET_UUID.equals(intent.getStringExtra("type"))) {
                value = intent.getStringExtra("value");
                TextView textView = findViewById(R.id.Weight2);
                textView.setText(getString(R.string.temperature_format, value));

                if (value != null) {
                    float temp = Float.parseFloat(value);
                    LimitLine limitLineL = new LimitLine(temp, getString(R.string.target_limit_line));
                    limitLineL.setLabelPosition(LEFT_BOTTOM);
                    lineChart.getAxisLeft().removeAllLimitLines();
                    lineChart.getAxisLeft().addLimitLine(limitLineL);
                    lineChart.getAxisLeft().setAxisMinimum(temp - 1);
                    lineChart.getAxisLeft().setAxisMaximum(temp + 1);
                    lineChart.invalidate();
                }
            }
            if (ConnectionService.TEMP_HISTORY_UUID.equals(intent.getStringExtra("type"))) {
                value = intent.getStringExtra("value");
                Log.println(INFO, "MainActivity", "onReceive" + value);
                ObjectMapper objectMapper = new ObjectMapper();
                try {
                    TempHistory tempHistory = objectMapper.readValue(value, TempHistory.class);
                    updateLineChart(tempHistory);
                } catch (IOException e) {
                    Log.e("MainActivity", "Error parsing temp history", e);
                }

            }
            if (ConnectionService.CONNECTION_STATUS_INTEND_EXTRA_NAME.equals(intent.getStringExtra("type"))) {
                value = intent.getStringExtra("value");
                TextView textView = findViewById(R.id.ConnectionStatus);
                textView.setText(value);
            }
            if (intent.getBooleanExtra(ConnectionService.STOP_APP, false)) {
                finishAndRemoveTask();
            }
        }
    }

    public void startAboutActivity(View view) {
        Intent myIntent = new Intent(MainActivity.this, AboutActivity.class);
        MainActivity.this.startActivity(myIntent);
    }

    public void plus(View view) {
        TextView textView = findViewById(R.id.Weight2);
        String weightString = textView.getText().toString();
        try {
            String unit = getString(R.string.temperature_unit);
            float weight = Float.parseFloat(weightString.substring(0, weightString.indexOf(unit)));
            weight += 0.5f;
            mConnectionService.writeTargetTemperature(weight);
        } catch (Exception e) {
            // ignore
        }
    }

    public void minus(View view) {
        TextView textView = findViewById(R.id.Weight2);
        String weightString = textView.getText().toString();
        try {
            String unit = getString(R.string.temperature_unit);
            float weight = Float.parseFloat(weightString.substring(0, weightString.indexOf(unit)));
            weight -= 0.5f;
            mConnectionService.writeTargetTemperature(weight);
        } catch (Exception e) {
            // ignore
        }
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        ArrayList<String> permissions = new ArrayList<>();
        permissions.add(Manifest.permission.ACCESS_COARSE_LOCATION);
        permissions.add(Manifest.permission.ACCESS_FINE_LOCATION);
        permissions.add(Manifest.permission.BLUETOOTH);
        permissions.add(Manifest.permission.BLUETOOTH_ADMIN);
        permissions.add(Manifest.permission.BLUETOOTH_SCAN);
        permissions.add(Manifest.permission.BLUETOOTH_CONNECT);

        receiver = new MyBroadcastReceiver();
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            this.registerReceiver(receiver, new IntentFilter(ConnectionService.ACTION), RECEIVER_EXPORTED);
            this.registerReceiver(receiver, new IntentFilter(ConnectionService.STOP_APP), RECEIVER_EXPORTED);
        } else {
            this.registerReceiver(receiver, new IntentFilter(ConnectionService.ACTION));
            this.registerReceiver(receiver, new IntentFilter(ConnectionService.STOP_APP));
        }

        this.requestPermissions(permissions.toArray(new String[0]), PERMISSION_REQUEST_CODE);
        setContentView(R.layout.activity_main);

        lineChart = findViewById(R.id.flowChart);

    }

    private void updateLineChart(TempHistory tempHistory) {
        ArrayList<Entry> values = new ArrayList<>();
        LineDataSet temperature_history;
        LineData data;
        if (lineChart.getData() != null) {
            lineChart.getData().clearValues();
        }

        int index = tempHistory.getStartIndex();

        for (int i = 0; i < tempHistory.getTemp().size(); i++) {
            Temp temp = tempHistory.getTemp().get((index + i) % 12);
            Log.println(INFO, "MainActivity", "gwetIndex" + ((index + i) % 12));
            Log.println(INFO, "MainActivity", "updateLineChart" + temp.getC());
            Log.println(INFO, "MainActivity", "updateLineChart" + temp.getT());
            float temperature = temp.getC();
            float time = (float) temp.getT() / 1000 / 60;
            if (temp.getC() > 0.0)
                values.add(new Entry(time, temperature));
        }

        temperature_history = new LineDataSet(values, getString(R.string.temperature_history_label));
        temperature_history.setValueFormatter(new MyValueFormatter());
        lineChart.getXAxis().setValueFormatter(new ValueFormatter() {
            @Override
            public String getFormattedValue(float value) {
                return BigDecimal.valueOf(value).setScale(1, RoundingMode.HALF_UP).toString() + getString(R.string.minutes_unit);
            }
        });

        lineChart.getAxisLeft().setValueFormatter(new ValueFormatter() {
            @Override
            public String getFormattedValue(float value) {
                return BigDecimal.valueOf(value).setScale(1, RoundingMode.HALF_UP).toString() + getString(R.string.temperature_unit);
            }
        });
        lineChart.getAxisRight().setEnabled(false);
        data = new LineData(temperature_history);
        lineChart.setData(data);
        lineChart.setDescription(null);
        lineChart.notifyDataSetChanged();
        lineChart.invalidate();
    }


    @Override
    public void onRequestPermissionsResult(int requestCode, @NonNull String[] permissions, @NonNull int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (requestCode == PERMISSION_REQUEST_CODE) {
            for (int i : grantResults)
                if (i != PackageManager.PERMISSION_GRANTED) {
                    UiUtil.makeToast(this, getString(R.string.missing_permission));
                    return;
                }
            startService();
        }
    }

    @Override
    protected void onStart() {
        super.onStart();
        if (ContextCompat.checkSelfPermission(MainActivity.this, Manifest.permission.BLUETOOTH_CONNECT)
                == PackageManager.PERMISSION_GRANTED &&
                ContextCompat.checkSelfPermission(MainActivity.this, Manifest.permission.BLUETOOTH_SCAN)
                        == PackageManager.PERMISSION_GRANTED
        )
            startService();


    }

    @Override
    protected void onResume() {
        super.onResume();
        if (mConnectionServiceBound) {
            String s = mConnectionService.connectionStatus();
            TextView textView = findViewById(R.id.ConnectionStatus);
            textView.setText(s);
        }
    }

    @Override
    protected void onStop() {
        if (mConnectionServiceBound) {
            unbindService(mServiceConnection);
            mConnectionServiceBound = false;
        }
        super.onStop();
    }

    @Override
    protected void onDestroy() {
        unregisterReceiver();
        super.onDestroy();
    }

    private void startService() {
        Intent intent = new Intent(this, ConnectionService.class);
        startForegroundService(intent);
        bindService(intent, mServiceConnection, Context.BIND_AUTO_CREATE);
    }

    private final ServiceConnection mServiceConnection = new ServiceConnection() {
        @Override
        public void onServiceDisconnected(ComponentName name) {
            mConnectionServiceBound = false;
        }

        @Override
        public void onServiceConnected(ComponentName name, IBinder service) {
            ConnectionService.ConnectionServiceBinder myBinder = (ConnectionService.ConnectionServiceBinder) service;
            mConnectionService = myBinder.getService();
            mConnectionServiceBound = true;
            mConnectionService.scanLeDevice(true);
        }
    };

    private void unregisterReceiver() {
        try {
            this.unregisterReceiver(receiver);
            receiver = null;
        } catch (Exception e) {
            // Nothing to do
        }
    }
}
