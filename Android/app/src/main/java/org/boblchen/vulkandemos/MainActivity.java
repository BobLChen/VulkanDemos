package org.boblchen.vulkandemos;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.os.Bundle;
import android.text.Editable;
import android.text.TextWatcher;
import android.view.View;
import android.view.ViewGroup;
import android.widget.BaseAdapter;
import android.widget.EditText;
import android.widget.ImageView;
import android.widget.ListView;
import android.widget.TextView;
import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

public final class MainActivity extends Activity {
    static { System.loadLibrary("vulkan_demos"); }

    // This process only probes capabilities. Rendering runs in :renderer.
    private static native int[] unsupportedSamples();
    private static final int[] UNSUPPORTED = unsupportedSamples();

    private final List<Sample> samples = new ArrayList<>();
    private final List<Sample> visible = new ArrayList<>();
    private final SampleAdapter adapter = new SampleAdapter();

    private static final class Sample {
        final int id;
        final String name;
        final String title;
        final String search;
        boolean supported = true;
        Bitmap icon;
        boolean loaded;

        Sample(String line) {
            int split = line.indexOf('_');
            int tab = line.indexOf('\t');
            id = Integer.parseInt(line.substring(0, split));
            name = line.substring(split + 1, tab);
            title = line.substring(tab + 1);
            search = String.format(Locale.ROOT, "%02d %s", id, line).toLowerCase(Locale.ROOT);
            for (int unavailable : UNSUPPORTED) {
                if (unavailable == -1 || unavailable == id) supported = false;
            }
        }
    }

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        try (BufferedReader input = new BufferedReader(new InputStreamReader(
                getAssets().open("samples.tsv"), StandardCharsets.UTF_8))) {
            String line;
            while ((line = input.readLine()) != null) {
                samples.add(new Sample(line));
            }
        } catch (IOException error) {
            throw new IllegalStateException("Missing sample catalog", error);
        }
        if (BuildConfig.DEBUG && state == null && getIntent().hasExtra("sample")) {
            int id = getIntent().getIntExtra("sample", -1);
            for (Sample sample : samples) {
                if (sample.id == id && sample.supported) {
                    launch(id, getIntent());
                    break;
                }
            }
            finish();
            return;
        }

        setContentView(R.layout.catalog);
        ListView list = findViewById(R.id.list);
        list.setAdapter(adapter);
        list.setOnItemClickListener((parent, view, position, id) -> launch(visible.get(position).id, null));
        EditText search = findViewById(R.id.search);
        search.addTextChangedListener(new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int a, int b, int c) {}
            @Override public void onTextChanged(CharSequence s, int a, int b, int c) {}
            @Override public void afterTextChanged(Editable s) { filter(s.toString()); }
        });
        filter("");
    }

    private void filter(String value) {
        String query = value.trim().toLowerCase(Locale.ROOT);
        visible.clear();
        for (Sample sample : samples) {
            if (sample.search.contains(query)) visible.add(sample);
        }
        adapter.notifyDataSetChanged();
        TextView count = findViewById(R.id.count);
        count.setText(getString(R.string.count, visible.size(), samples.size()));
    }

    private void launch(int id, Intent options) {
        Intent demo = new Intent(this, DemoActivity.class).putExtra("sample", id);
        if (BuildConfig.DEBUG && options != null) {
            demo.putExtra("frames", Math.max(0, Math.min(600, options.getIntExtra("frames", 0))));
            demo.putExtra("run", options.getIntExtra("run", 0));
            demo.putExtra("exercise", options.getBooleanExtra("exercise", false));
        }
        startActivity(demo);
    }

    private final class SampleAdapter extends BaseAdapter {
        @Override public boolean areAllItemsEnabled() { return false; }
        @Override public boolean isEnabled(int index) { return getItem(index).supported; }
        @Override public int getCount() { return visible.size(); }
        @Override public Sample getItem(int index) { return visible.get(index); }
        @Override public long getItemId(int index) { return getItem(index).id; }

        @Override public View getView(int index, View row, ViewGroup parent) {
            if (row == null) row = getLayoutInflater().inflate(R.layout.sample, parent, false);
            Sample sample = getItem(index);
            ((TextView) row.findViewById(R.id.id)).setText(String.format(Locale.ROOT, "%02d", sample.id));
            ((TextView) row.findViewById(R.id.title)).setText(sample.title);
            TextView name = row.findViewById(R.id.name);
            name.setText(sample.supported ? sample.name : getString(R.string.unsupported, sample.name));
            row.setAlpha(sample.supported ? 1f : 0.55f);
            if (!sample.loaded) {
                sample.loaded = true;
                if (sample.id >= 2 && sample.id <= 58) {
                    BitmapFactory.Options options = new BitmapFactory.Options();
                    options.inSampleSize = 2;
                    try (InputStream input = getAssets().open("icons/" + sample.id + ".png")) {
                        sample.icon = BitmapFactory.decodeStream(input, null, options);
                    } catch (IOException ignored) {
                        // A preview is optional.
                    }
                }
            }
            ImageView preview = row.findViewById(R.id.preview);
            if (sample.icon != null) preview.setImageBitmap(sample.icon);
            else preview.setImageResource(R.drawable.ic_launcher);
            return row;
        }
    }
}
