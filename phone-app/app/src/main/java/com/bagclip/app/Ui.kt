package com.bagclip.app

import android.animation.ObjectAnimator
import android.animation.ValueAnimator
import android.annotation.SuppressLint
import android.content.Context
import android.content.res.ColorStateList
import android.content.res.Configuration
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.Drawable
import android.graphics.drawable.GradientDrawable
import android.graphics.drawable.RippleDrawable
import android.text.InputType
import android.text.TextUtils
import android.view.Gravity
import android.view.MotionEvent
import android.view.View
import android.view.ViewGroup
import android.view.animation.DecelerateInterpolator
import android.view.animation.OvershootInterpolator
import android.widget.EditText
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.SeekBar
import android.widget.Switch
import android.widget.TextView

/**
 * The app's look: panda colours (cream and black, bamboo green for "good", blush pink for fun)
 * and a few rounded, squishy components built from plain Android views, so the app still
 * needs no libraries. Light or dark follows the phone's dark theme setting.
 */
@SuppressLint("UseSwitchCompatOrMaterialCode")
class Ui(private val ctx: Context) {
    val dark = (ctx.resources.configuration.uiMode and Configuration.UI_MODE_NIGHT_MASK) ==
        Configuration.UI_MODE_NIGHT_YES

    val bg = if (dark) 0xFF121214.toInt() else 0xFFF7F5F0.toInt()        // fur cream
    val surface = if (dark) 0xFF1E1E22.toInt() else 0xFFFFFFFF.toInt()   // cards
    val well = if (dark) 0xFF2A2A30.toInt() else 0xFFF1EEE7.toInt()      // fields and tracks inside cards
    val raised = if (dark) 0xFF3A3A42.toInt() else 0xFFFFFFFF.toInt()    // the chosen segment
    val line = if (dark) 0xFF2E2E35.toInt() else 0xFFE8E4DA.toInt()
    val ink = if (dark) 0xFFF2F2F2.toInt() else 0xFF1F1F24.toInt()       // panda black
    val onInk = if (dark) 0xFF121214.toInt() else 0xFFFFFFFF.toInt()
    val muted = if (dark) 0xFFA0A0A8.toInt() else 0xFF6B6B73.toInt()
    val bamboo = if (dark) 0xFF6FD08A.toInt() else 0xFF5BB974.toInt()
    val blush = 0xFFF6A6B2.toInt()
    val amber = 0xFFF5B342.toInt()
    val red = 0xFFE5484D.toInt()
    val pandaBlack = 0xFF1F1F24.toInt()

    val medium: Typeface = Typeface.create("sans-serif-medium", Typeface.NORMAL)
    val heavy: Typeface = Typeface.create("sans-serif", Typeface.BOLD)

    fun dp(v: Int) = (v * ctx.resources.displayMetrics.density).toInt()
    fun dpf(v: Float) = v * ctx.resources.displayMetrics.density

    /** [color] with its opacity set to [a] (0..1). */
    fun alpha(color: Int, a: Float) = (color and 0x00FFFFFF) or ((a * 255).toInt() shl 24)

    fun rounded(color: Int, radius: Float, stroke: Int? = null, strokeDp: Float = 1f, oval: Boolean = false) =
        GradientDrawable().apply {
            if (oval) setShape(GradientDrawable.OVAL) else cornerRadius = dpf(radius)
            setColor(color)
            stroke?.let { setStroke(dpf(strokeDp).toInt().coerceAtLeast(1), it) }
        }

    /** A rounded background with a touch ripple clipped to its shape. */
    fun pressable(color: Int, radius: Float): Drawable =
        RippleDrawable(ColorStateList.valueOf(alpha(ink, 0.12f)), rounded(color, radius), rounded(Color.WHITE, radius))

    fun lp(top: Int = 0, w: Int = ViewGroup.LayoutParams.MATCH_PARENT, weight: Float = 0f) =
        LinearLayout.LayoutParams(w, ViewGroup.LayoutParams.WRAP_CONTENT, weight).apply { topMargin = dp(top) }

    fun wrap() = LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT)

    fun text(
        parent: ViewGroup, s: String, size: Float, color: Int = ink, face: Typeface? = null,
        params: ViewGroup.LayoutParams = lp(),
    ): TextView = TextView(ctx).apply {
        text = s
        textSize = size
        setTextColor(color)
        face?.let { typeface = it }
        setLineSpacing(0f, 1.15f)
        parent.addView(this, params)
    }

    fun hint(parent: ViewGroup, s: String, top: Int = 4) = text(parent, s, 13.5f, muted, params = lp(top))

    /** A rounded white card with an optional title; returns the column to add things to. */
    fun card(parent: ViewGroup, title: String? = null): LinearLayout = LinearLayout(ctx).apply {
        orientation = LinearLayout.VERTICAL
        background = rounded(surface, 24f, if (dark) null else line)
        if (!dark) elevation = dpf(1.5f)
        setPadding(dp(18), dp(16), dp(18), dp(18))
        parent.addView(this, lp(top = 14))
        if (title != null) text(this, title, 18f, ink, medium, lp()).also { tag = it }
    }

    /** The title TextView of a [card], so it can be changed later. */
    fun cardTitle(card: LinearLayout) = card.tag as TextView

    /** Shrinks a little while pressed and springs back, like a React Native Pressable. */
    @SuppressLint("ClickableViewAccessibility")
    fun squish(v: View) {
        v.setOnTouchListener { view, e ->
            when (e.actionMasked) {
                MotionEvent.ACTION_DOWN -> view.animate().scaleX(0.96f).scaleY(0.96f)
                    .setInterpolator(DecelerateInterpolator()).setDuration(90).start()
                MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> view.animate().scaleX(1f).scaleY(1f)
                    .setInterpolator(OvershootInterpolator(2.5f)).setDuration(260).start()
            }
            false   // let the click go through
        }
    }

    /** A big round button. */
    fun pill(parent: ViewGroup, s: String, fill: Int, textColor: Int, top: Int = 14, onClick: () -> Unit): TextView =
        TextView(ctx).apply {
            text = s
            textSize = 16f
            typeface = medium
            gravity = Gravity.CENTER
            minHeight = dp(52)
            setPadding(dp(20), dp(14), dp(20), dp(14))
            restyle(this, fill, textColor)
            isClickable = true
            isFocusable = true
            setOnClickListener { onClick() }
            squish(this)
            parent.addView(this, lp(top))
        }

    fun restyle(pill: TextView, fill: Int, textColor: Int) {
        pill.background = pressable(fill, 999f)
        pill.setTextColor(textColor)
    }

    /** A plain tappable row of text, for less important actions. */
    fun linkRow(parent: ViewGroup, s: String, color: Int = ink, top: Int = 4, onClick: () -> Unit): TextView =
        TextView(ctx).apply {
            text = s
            textSize = 16f
            typeface = medium
            setTextColor(color)
            setPadding(dp(10), dp(14), dp(10), dp(14))
            background = pressable(Color.TRANSPARENT, 14f)
            isClickable = true
            isFocusable = true
            setOnClickListener { onClick() }
            parent.addView(this, lp(top))
        }

    // ---------- setup steps ----------

    class Step(val n: Int, val badge: TextView, val title: TextView, val hint: TextView)

    /** A numbered setup step: the number turns into a green tick when [setStep] says it's done. */
    fun step(parent: ViewGroup, n: Int, title: String, help: String, onClick: () -> Unit): Step {
        val row = LinearLayout(ctx).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(8), dp(12), dp(8), dp(12))
            background = pressable(Color.TRANSPARENT, 16f)
            isClickable = true
            isFocusable = true
            setOnClickListener { onClick() }
        }
        val badge = TextView(ctx).apply { gravity = Gravity.CENTER; textSize = 14f; typeface = heavy }
        row.addView(badge, LinearLayout.LayoutParams(dp(34), dp(34)))
        val texts = LinearLayout(ctx).apply { orientation = LinearLayout.VERTICAL; setPadding(dp(14), 0, dp(8), 0) }
        row.addView(texts, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
        val t = text(texts, title, 16f, ink, medium)
        val h = hint(texts, help, top = 2)
        text(row, "›", 24f, muted, params = wrap())
        parent.addView(row, lp(top = 4))
        return Step(n, badge, t, h).also { setStep(it, done = false) }
    }

    fun setStep(s: Step, done: Boolean, title: String? = null, showHint: Boolean = !done) {
        s.badge.text = if (done) "✓" else s.n.toString()
        s.badge.background = if (done) rounded(bamboo, 0f, oval = true)
                             else rounded(Color.TRANSPARENT, 0f, ink, strokeDp = 1.5f, oval = true)
        s.badge.setTextColor(if (done) Color.WHITE else ink)
        title?.let { s.title.text = it }
        s.hint.visibility = if (showHint) View.VISIBLE else View.GONE
    }

    // ---------- status chip ----------

    class Chip(val root: LinearLayout, val dot: View, val label: TextView) {
        var pulse: ObjectAnimator? = null
        var key = ""
    }

    /** A small rounded label with a coloured dot, e.g. "● Connected". */
    fun chip(parent: ViewGroup): Chip {
        val root = LinearLayout(ctx).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(dp(12), dp(7), dp(14), dp(7))
        }
        val dot = View(ctx)
        root.addView(dot, LinearLayout.LayoutParams(dp(9), dp(9)).apply { rightMargin = dp(8) })
        val label = text(root, "", 13.5f, ink, medium, wrap())
        parent.addView(root, wrap())
        return Chip(root, dot, label)
    }

    fun setChip(c: Chip, color: Int, word: String, pulsing: Boolean) {
        val key = "$color|$word|$pulsing"
        if (key == c.key) return
        c.key = key
        c.root.background = rounded(alpha(color, if (dark) 0.22f else 0.18f), 999f)
        c.dot.background = rounded(color, 0f, oval = true)
        c.label.text = word
        c.pulse?.cancel()
        c.pulse = null
        c.dot.alpha = 1f
        if (pulsing) {
            c.pulse = ObjectAnimator.ofFloat(c.dot, View.ALPHA, 1f, 0.2f).apply {
                duration = 650
                repeatCount = ValueAnimator.INFINITE
                repeatMode = ValueAnimator.REVERSE
                start()
            }
        }
    }

    /** Stops the dot's animation (when the screen goes away); the next [setChip] restarts it. */
    fun stopChip(c: Chip) {
        c.pulse?.cancel()
        c.pulse = null
        c.key = ""
    }

    // ---------- inputs ----------

    class Segmented(val items: List<TextView>) { var selected = 0 }

    /** A row of options where exactly one is picked (like iOS's segmented control). */
    fun segmented(parent: ViewGroup, options: List<String>, top: Int = 8): Segmented {
        val root = LinearLayout(ctx).apply {
            orientation = LinearLayout.HORIZONTAL
            background = rounded(well, 999f)
            setPadding(dp(4), dp(4), dp(4), dp(4))
        }
        val items = options.map { o ->
            TextView(ctx).apply {
                text = o
                gravity = Gravity.CENTER
                textSize = 15f
                setPadding(0, dp(10), 0, dp(10))
                root.addView(this, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
            }
        }
        val seg = Segmented(items)
        items.forEachIndexed { i, v -> v.setOnClickListener { select(seg, i) } }
        parent.addView(root, lp(top))
        select(seg, 0)
        return seg
    }

    fun select(s: Segmented, i: Int) {
        s.selected = i
        s.items.forEachIndexed { j, v ->
            val on = j == i
            v.background = if (on) rounded(raised, 999f) else null
            v.elevation = if (on && !dark) dpf(1f) else 0f
            v.setTextColor(if (on) ink else muted)
            v.typeface = if (on) medium else Typeface.DEFAULT
        }
    }

    /** A label, a value on the right, and a green slider under them. */
    fun slider(parent: ViewGroup, label: String, max: Int, show: (Int) -> String): SeekBar {
        val row = LinearLayout(ctx).apply { orientation = LinearLayout.HORIZONTAL }
        text(row, label, 15f, ink, params = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
        val value = text(row, "", 15f, muted, medium, wrap())
        parent.addView(row, lp(top = 16))
        return SeekBar(ctx).apply {
            this.max = max
            progressTintList = ColorStateList.valueOf(bamboo)
            thumbTintList = ColorStateList.valueOf(bamboo)
            progressBackgroundTintList = ColorStateList.valueOf(if (dark) muted else line)
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                override fun onProgressChanged(bar: SeekBar, p: Int, fromUser: Boolean) { value.text = show(p) }
                override fun onStartTrackingTouch(bar: SeekBar) {}
                override fun onStopTrackingTouch(bar: SeekBar) {}
            })
            value.text = show(progress)
            parent.addView(this, lp(top = 4))
        }
    }

    /** A rounded number box with a unit after it ("8 sec"). */
    fun numberField(parent: ViewGroup, label: String, unit: String, params: ViewGroup.LayoutParams): EditText {
        val box = LinearLayout(ctx).apply { orientation = LinearLayout.VERTICAL }
        text(box, label, 14f, muted)
        val field = LinearLayout(ctx).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            background = rounded(well, 16f)
            setPadding(dp(14), 0, dp(14), 0)
        }
        val edit = EditText(ctx).apply {
            inputType = InputType.TYPE_CLASS_NUMBER
            background = null
            textSize = 17f
            typeface = medium
            setTextColor(ink)
            setHintTextColor(muted)
            hint = "–"
            maxLines = 1
            setPadding(0, dp(12), 0, dp(12))
        }
        field.addView(edit, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
        text(field, unit, 14f, muted, params = wrap())
        box.addView(field, lp(top = 6))
        parent.addView(box, params)
        return edit
    }

    /** A label with an on/off switch on the right, in bamboo green. */
    fun switchRow(parent: ViewGroup, label: String): Switch {
        val row = LinearLayout(ctx).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        text(row, label, 15f, ink, params = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
        val states = arrayOf(intArrayOf(android.R.attr.state_checked), intArrayOf())
        val sw = Switch(ctx).apply {
            thumbTintList = ColorStateList(states, intArrayOf(bamboo, if (dark) 0xFF8A8A92.toInt() else Color.WHITE))
            trackTintList = ColorStateList(states, intArrayOf(alpha(bamboo, 0.5f), alpha(muted, 0.45f)))
        }
        row.addView(sw, wrap())
        parent.addView(row, lp(top = 18))
        return sw
    }

    // ---------- messages ----------

    /** A dark rounded message that floats above the bottom of the screen; hidden until used. */
    fun toast(parent: FrameLayout): TextView = TextView(ctx).apply {
        textSize = 14.5f
        setTextColor(onInk)
        setLineSpacing(0f, 1.15f)
        background = rounded(ink, 18f)
        elevation = dpf(8f)
        setPadding(dp(18), dp(14), dp(18), dp(14))
        visibility = View.GONE
        maxLines = 6
        ellipsize = TextUtils.TruncateAt.END
        parent.addView(this, FrameLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.BOTTOM,
        ).apply { setMargins(dp(16), 0, dp(16), dp(20)) })
    }
}
