    // ════════════════════════════════════════════════════════════════════════
    // dynamic-eq Task 5.3 + the W5 polish (Taylor, 2026-11-17). Included inside
    // Driver after Rows41.inc. The page's module scope is closed, so the rows
    // read what draw() PAINTS (kBenchScript5's paint log of #curve) and the DOM.
    //   E-dyn-ring    a dyn ring only on armed bands: solid while live, dashed idle
    //   E-dyn-sel     (polish 1) the selected dyn node's ring at r + 5.5, clear of
    //                 the ink selection ring (r + 3); unselected at r + 4.5
    //   E-dyn-static  (polish 2) a band with a live curve also strokes its static
    //                 response, pigment alpha 0.45, 1 px; none without live keys
    //   E-dyn-ghost   (polish 4) a hollow r 4.5 marker at (f0, gain + liveDb),
    //                 within 1 px of the live response at f0, under the node, only
    //                 while |liveDb| >= 0.1; hover on it = no handle, a press goes
    //                 to the plot
    //   E-dyn-halo    (polish 3) on a listened dynamic node the halo is stroked
    //                 before the ring, clipped out of the ring's annulus
    //   E-dyn-live    the composite plays the live response (within 1 px), and
    //                 the live curve repaints at 60 Hz while the offset moves
    //   E-dyn-off     row 2 disabled (not hidden) for the 4 gainless types,
    //                 enabled for the 4 gain types
    //   E-dyn-auto    the Threshold suffix flips with Auto (and survives a
    //                 language re-apply), and the page text = the host text
    //   E-dyn-fps8 / E-dyn-fps24  (two-tier, Taylor 2026-11-17; see addDynFpsRows)
    // ════════════════════════════════════════════════════════════════════════

    /** Modulates feeder.amp in dB (centre +- depth, sine at hz) from its own thread. */
    struct AmpLfo
    {
        std::atomic<bool> on { false };
        std::thread th;
        void start (Feeder& f, double centreDb, double depthDb, double hz)
        {
            stop();
            on = true;
            th = std::thread ([this, &f, centreDb, depthDb, hz]
            {
                const auto t0 = std::chrono::steady_clock::now();
                while (on.load())
                {
                    const double t = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
                    f.amp = std::pow (10.0, (centreDb + depthDb * std::sin (2.0 * juce::MathConstants<double>::pi * hz * t)) / 20.0);
                    std::this_thread::sleep_for (std::chrono::milliseconds (2));
                }
            });
        }
        void stop() { on = false; if (th.joinable()) th.join(); }
        ~AmpLfo() { stop(); }
    };
    AmpLfo ampLfo;

    static constexpr int kPig5[8][3] = { { 0x8F, 0x62, 0x12 }, { 0xA2, 0x3B, 0x2E }, { 0x2C, 0x72, 0x65 }, { 0x34, 0x40, 0x6E },
                                         { 0x8A, 0x4B, 0x22 }, { 0x55, 0x70, 0x3E }, { 0x7A, 0x3F, 0x6A }, { 0x1F, 0x56, 0x73 } };   // PIGMENTS

    static bool rgbIs (const juce::var& st, int r, int g, int b, double alpha)
    {
        if (! st.isArray() || st.size() < 4) return false;
        return std::abs ((double) st[0] - r) <= 1.0 && std::abs ((double) st[1] - g) <= 1.0 && std::abs ((double) st[2] - b) <= 1.0
            && (alpha < 0 || std::abs ((double) st[3] - alpha) <= 0.02);
    }
    static bool pigIs (const juce::var& st, int band, double alpha) { const int* c = kPig5[(band - 1) % 8]; return rgbIs (st, c[0], c[1], c[2], alpha); }
    static bool inkIs (const juce::var& st, double alpha) { return rgbIs (st, 60, 47, 47, alpha); }

    /** Arc ops of a frame: one arc each, centred within 0.75 px of (x, y). */
    struct ArcOp { juce::String k; int seq; juce::var style; double lw, r; bool dash; juce::var clip; };
    static std::vector<ArcOp> arcsAt (const juce::var& frame, double x, double y)
    {
        std::vector<ArcOp> out;
        if (auto* a = frame["arcs"].getArray())
            for (auto& op : *a)
            {
                const auto arcs = op["arcs"];
                if (arcs.size() != 1) continue;
                const auto c = arcs[0];
                if (std::hypot ((double) c[0] - x, (double) c[1] - y) > 0.75) continue;
                out.push_back ({ op["k"].toString(), (int) op["seq"], op["style"], op["lw"].isVoid() ? 0.0 : (double) op["lw"], (double) c[2], (bool) op["dash"], op["clip"] });
            }
        return out;
    }
    /** The node's own disc: a filled arc in the band pigment (r 10, or 11.5 selected). */
    static double nodeR (const std::vector<ArcOp>& ops, int band, int* seq = nullptr)
    {
        for (auto& o : ops) if (o.k == "f" && pigIs (o.style, band, 1.0)) { if (seq) *seq = o.seq; return o.r; }
        return -1.0;
    }
    /** Dyn rings: stroked, pigment at full alpha, 1 px, larger than the node. */
    static std::vector<ArcOp> dynRings (const std::vector<ArcOp>& ops, int band, double r)
    {
        std::vector<ArcOp> out;
        for (auto& o : ops) if (o.k == "s" && pigIs (o.style, band, 1.0) && std::abs (o.lw - 1.0) < 1e-6 && o.r > r + 1.0) out.push_back (o);
        return out;
    }
    /** Stroked polylines in a colour: their y at xs[i]. */
    static std::vector<juce::var> linesIn (const juce::var& frame, std::function<bool (const juce::var&)> styleOk)
    {
        std::vector<juce::var> out;
        if (auto* a = frame["lines"].getArray())
            for (auto& l : *a) if (styleOk (l["style"])) out.push_back (l);
        return out;
    }

    /** dB of band b's packet (1-based) at f from the bench's own DisplayModel:
        the static arrays, or the live ones (`live`). NaN when absent. */
    double pkDb (int b, double f, bool live)
    {
        const auto pk = refModel->packetFor (b - 1);
        juce::var src = pk;
        if (live)
        {
            if (! pk.hasProperty ("liveSections")) return std::nan ("");
            auto o = obj();
            o.getDynamicObject()->setProperty ("sections", pk["liveSections"]);
            o.getDynamicObject()->setProperty ("onePoles", pk["liveOnePoles"]);
            src = o;
        }
        const double w = 2.0 * juce::MathConstants<double>::pi * f / refModel->getSampleRate();
        return 20.0 * std::log10 (std::abs (bandResponse (src, w)));
    }

    /** The dyn scene: b03 Bell 1 kHz +3 Q 1, range -12, thr -20, 2 / 20 ms
        (armed; a -6 dBFS 1 kHz sine holds it at the -12 limit); b05 Bell 4 kHz
        -4 (unarmed); b07 High Shelf 8 kHz 0 dB, range +6, thr -20 (armed; its
        key hears ~nothing of 1 kHz: idle, liveDb 0). */
    void dynScene()
    {
        neutral();
        bandSet (3, 0, 1000.0, 3.0, 1.0);
        setS (bp (3, "dyn_range"), -12.0); setS (bp (3, "dyn_threshold"), -20.0);
        setS (bp (3, "dyn_attack"), 2.0);  setS (bp (3, "dyn_release"), 20.0);
        bandSet (5, 0, 4000.0, -4.0, 1.0);
        bandSet (7, 2, 8000.0, 0.0, 0.71);
        setS (bp (7, "dyn_range"), 6.0); setS (bp (7, "dyn_threshold"), -20.0);
    }

    void frameCall (const juce::String& name, std::shared_ptr<std::vector<double>> xs, std::function<void (const juce::var&)> then)
    {
        const auto tag = "df-" + name + juce::String (jsTag++);
        steps.push_back ([this, tag, xs]
        {
            keyed.erase ("dynFrame:" + tag);
            juce::Array<juce::var> a; for (double x : *xs) a.add (x);
            js ("window.__bench.dynFrame(" + juce::JSON::toString (tag) + "," + juce::JSON::toString (juce::var (a), true) + ");");
            return true;
        });
        steps.push_back (waitFor ("dynFrame:" + tag, 4000.0, true));
        steps.push_back ([this, tag, then] { then (keyed.count ("dynFrame:" + tag) ? keyed["dynFrame:" + tag].second : juce::var()); return true; });
    }

    void jsCall5 (const juce::String& fn, const juce::String& report, juce::Array<juce::var> args, std::function<void (const juce::var&)> then, double timeoutMs = 6000.0)
    {
        const auto tag = "d5-" + juce::String (jsTag++);
        steps.push_back ([this, fn, report, tag, args]
        {
            keyed.erase (report + ":" + tag);
            juce::StringArray parts { juce::JSON::toString (tag) };
            for (auto& a : args) parts.add (juce::JSON::toString (a, true));
            js ("window.__bench." + fn + "(" + parts.joinIntoString (",") + ");");
            return true;
        });
        steps.push_back (waitFor (report + ":" + tag, timeoutMs, true));
        steps.push_back ([this, report, tag, then] { then (keyed.count (report + ":" + tag) ? keyed[report + ":" + tag].second : juce::var()); return true; });
    }

    int enabledCount() { int n = 0; for (int b = 1; b <= 24; ++b) n += getB (bp (b, "enabled")) ? 1 : 0; return n; }

    void addTests5()
    {
        now ([this] { ampLfo.stop(); neutral(); feeder.stop(); });
        addNative ("d5-ls0", "setListenBand", { 0 }, [] (const juce::var&) {});
        steps.push_back (sleep (200.0));

        // ── the scene, loud and steady: b03 at the -12 limit ────────────────
        now ([this] { dynScene(); feedStart (48000.0, 512, 2); feedSine (1000.0, -6.0); });
        steps.push_back (sleep (1500.0));
        call ("clickChip", { 5 }, "chip");
        steps.push_back (sleep (250.0));
        readGeom();

        auto xs = std::make_shared<std::vector<double>>();
        auto ex = std::make_shared<std::map<juce::String, double>>();
        now ([this, xs, ex]
        {
            refModel->poll();
            auto& e = *ex;
            e["x3"] = fxP (1000.0); e["x3off"] = fxP (1400.0); e["x7"] = fxP (8000.0);
            e["y3"] = nodeXY (3).second; e["y5"] = nodeXY (5).second; e["x5"] = fxP (4000.0); e["y7"] = nodeXY (7).second;
            e["live3"] = proc->getBandDynLiveDb (2); e["live7"] = proc->getBandDynLiveDb (6);
            e["stat3off"] = pkDb (3, 1400.0, false); e["live3off"] = pkDb (3, 1400.0, true);
            e["live3f0"] = pkDb (3, 1000.0, true);
            // the composite at f0 (all Stereo: dB add), live vs static
            e["sumLive"] = pkDb (3, 1000.0, true) + pkDb (5, 1000.0, false) + pkDb (7, 1000.0, false);
            e["sumStatic"] = pkDb (3, 1000.0, false) + pkDb (5, 1000.0, false) + pkDb (7, 1000.0, false);
            *xs = { e["x3"], e["x3off"], e["x7"] };
        });

        // ── frame A: b05 selected; b03 live, b07 idle ───────────────────────
        frameCall ("A", xs, [this, ex] (const juce::var& f)
        {
            auto& e = *ex;
            const auto a3 = arcsAt (f, e["x3"], e["y3"]), a5 = arcsAt (f, e["x5"], e["y5"]), a7 = arcsAt (f, e["x7"], e["y7"]);
            const double r3 = nodeR (a3, 3), r5 = nodeR (a5, 5), r7 = nodeR (a7, 7);
            const auto d3 = dynRings (a3, 3, r3), d5 = dynRings (a5, 5, r5), d7 = dynRings (a7, 7, r7);
            auto d = obj(); auto* o = d.getDynamicObject();
            o->setProperty ("nodeR", juce::String (r3) + " / " + juce::String (r5) + " / " + juce::String (r7));
            o->setProperty ("rings", juce::String ((int) d3.size()) + " / " + juce::String ((int) d5.size()) + " / " + juce::String ((int) d7.size()));
            o->setProperty ("ringR3", d3.empty() ? -1.0 : d3[0].r); o->setProperty ("ringR7", d7.empty() ? -1.0 : d7[0].r);
            o->setProperty ("live3", e["live3"]); o->setProperty ("live7", e["live7"]); o->setProperty ("nOps", f["nOps"]);
            verdict ("E-dyn-ring", "vacuity: frame logged, the three nodes found (r 10 / 11.5 selected / 10), b03 live (|liveDb| >= 1), b07 idle (0)",
                     (int) f["nOps"] > 20 && r3 == 10.0 && r5 == 11.5 && r7 == 10.0 && std::abs (e["live3"]) >= 1.0 && e["live7"] == 0.0, d);
            verdict ("E-dyn-ring", "b03 armed + live: one solid ring at r + 4.5", d3.size() == 1 && std::abs (d3[0].r - 14.5) < 1e-6 && ! d3[0].dash, d);
            verdict ("E-dyn-ring", "b07 armed, idle: one dashed ring at r + 4.5", d7.size() == 1 && std::abs (d7[0].r - 14.5) < 1e-6 && d7[0].dash, d);
            verdict ("E-dyn-ring", "b05 unarmed: no dyn ring", d5.empty(), d);

            // E-dyn-static (polish 2)
            const auto st3 = linesIn (f, [] (const juce::var& s) { return pigIs (s, 3, 0.45); });
            const auto lv3 = linesIn (f, [] (const juce::var& s) { return pigIs (s, 3, 0.72); });
            const auto st5 = linesIn (f, [] (const juce::var& s) { return pigIs (s, 5, 0.45); });
            const auto st7 = linesIn (f, [] (const juce::var& s) { return pigIs (s, 7, 0.45); });
            const double wantS = gyP (e["stat3off"]), wantL = gyP (e["live3off"]);
            const double gotS = st3.size() == 1 && ! st3[0]["ys"][1].isVoid() ? (double) st3[0]["ys"][1] : -1e9;
            const double gotL = lv3.size() == 1 && ! lv3[0]["ys"][1].isVoid() ? (double) lv3[0]["ys"][1] : -1e9;
            auto s = obj(); auto* so = s.getDynamicObject();
            so->setProperty ("staticLines", (int) st3.size()); so->setProperty ("liveLines", (int) lv3.size());
            so->setProperty ("staticY", gotS); so->setProperty ("wantStaticY", wantS); so->setProperty ("liveY", gotL); so->setProperty ("wantLiveY", wantL);
            so->setProperty ("lw", st3.size() == 1 ? st3[0]["lw"] : juce::var());
            verdict ("E-dyn-static", "b03 (live): one static line, pigment alpha 0.45, 1 px, solid, within 1 px of the static response at 1.4 kHz",
                     st3.size() == 1 && std::abs ((double) st3[0]["lw"] - 1.0) < 1e-6 && ! (bool) st3[0]["dash"] && std::abs (gotS - wantS) <= 1.0, s);
            verdict ("E-dyn-static", "b03: the live line (alpha 0.72) within 1 px of the live response; the two lines > 5 px apart (vacuity)",
                     lv3.size() == 1 && std::abs (gotL - wantL) <= 1.0 && std::abs (wantL - wantS) > 5.0, s);
            verdict ("E-dyn-static", "no static line on b05 (unarmed) or b07 (armed, no live keys)", st5.empty() && st7.empty(), s);
            int lvSeq = lv3.size() == 1 ? (int) lv3[0]["seq"] : -1, stSeq = st3.size() == 1 ? (int) st3[0]["seq"] : -1;
            verdict ("E-dyn-static", "the static line is stroked before (under) the live line", stSeq >= 0 && lvSeq > stSeq, s);

            // E-dyn-ghost (polish 4), position
            int ghosts3 = 0, ghostsOther = 0; double gx = -1, gy = -1; int gSeq = -1;
            if (auto* arr = f["arcs"].getArray())
                for (auto& op : *arr)
                {
                    if (op["k"].toString() != "s" || op["arcs"].size() != 1 || std::abs ((double) op["arcs"][0][2] - 4.5) > 1e-6) continue;
                    if (pigIs (op["style"], 3, 0.9)) { ++ghosts3; gx = op["arcs"][0][0]; gy = op["arcs"][0][1]; gSeq = op["seq"]; }
                    else if (pigIs (op["style"], 5, -1) || pigIs (op["style"], 7, -1)) ++ghostsOther;
                }
            int node3Seq = -1; nodeR (a3, 3, &node3Seq);
            const double wantGy = gyP (getS (bp (3, "gain")) + e["live3"]), wantResp = gyP (e["live3f0"]);
            auto g = obj(); auto* go = g.getDynamicObject();
            go->setProperty ("ghostXY", juce::String (gx, 2) + ", " + juce::String (gy, 2));
            go->setProperty ("want", juce::String (e["x3"], 2) + ", " + juce::String (wantGy, 2) + " (live response at f0 " + juce::String (wantResp, 2) + ")");
            go->setProperty ("nodeY", e["y3"]); go->setProperty ("ghostSeq", gSeq); go->setProperty ("nodeSeq", node3Seq);
            ex->operator[] ("gx") = gx; ex->operator[] ("gy") = gy;
            verdict ("E-dyn-ghost", "b03: one hollow r 4.5 ghost (pigment 0.9, stroke only) at x = f0 and y within 1 px of gain + liveDb AND of the live response at f0",
                     ghosts3 == 1 && std::abs (gx - e["x3"]) <= 0.75 && std::abs (gy - wantGy) <= 1.0 && std::abs (gy - wantResp) <= 1.0, g);
            verdict ("E-dyn-ghost", "vacuity: the ghost is > 20 px from the node (the offset moved it)", std::abs (gy - e["y3"]) > 20.0, g);
            verdict ("E-dyn-ghost", "the ghost is painted under the node (earlier op)", gSeq >= 0 && node3Seq > gSeq, g);
            verdict ("E-dyn-ghost", "no ghost on b05 (unarmed) or b07 (|liveDb| < 0.1)", ghostsOther == 0, g);

            // E-dyn-live (a): the composite at f0 plays the live response
            const auto ink = linesIn (f, [] (const juce::var& st) { return inkIs (st, 1.0); });
            const double wantSum = gyP (e["sumLive"]), staticSum = gyP (e["sumStatic"]);
            const double gotSum = ink.size() == 1 && ! ink[0]["ys"][0].isVoid() ? (double) ink[0]["ys"][0] : -1e9;
            auto l = obj(); auto* lo = l.getDynamicObject();
            lo->setProperty ("inkLines", (int) ink.size()); lo->setProperty ("compositeY", gotSum);
            lo->setProperty ("wantLiveY", wantSum); lo->setProperty ("staticY", staticSum);
            verdict ("E-dyn-live", "the composite at f0 is within 1 px of the composition with b03's LIVE response (and > 5 px from the static one)",
                     ink.size() == 1 && std::abs (gotSum - wantSum) <= 1.0 && std::abs (wantSum - staticSum) > 5.0, l);
        });

        // ── E-dyn-ghost: not a handle ───────────────────────────────────────
        {
            auto curGhost = std::make_shared<juce::String>(), curNode = std::make_shared<juce::String>();
            auto before = std::make_shared<std::array<double, 3>>();
            const auto ghostCall = [this, ex] (const juce::String& fn, const juce::String& report, bool atNode, std::function<void (const juce::var&)> then)
            {
                const auto tag = "gh-" + juce::String (jsTag++);
                steps.push_back ([this, fn, ex, tag, atNode]
                {
                    keyed.erase ("cursor:" + tag); keyed.erase ("done:" + tag);
                    const double x = atNode ? (*ex)["x3"] : (*ex)["gx"], y = atNode ? (*ex)["y3"] : (*ex)["gy"];
                    js ("window.__bench." + fn + "('" + tag + "'," + juce::String (x) + "," + juce::String (y) + ");");
                    return true;
                });
                steps.push_back (waitFor (report + ":" + tag, 4000.0, true));
                steps.push_back ([this, report, tag, then] { then (keyed.count (report + ":" + tag) ? keyed[report + ":" + tag].second : juce::var()); return true; });
            };
            ghostCall ("cursorAt", "cursor", false, [curGhost] (const juce::var& v) { *curGhost = v["cursor"].toString(); });
            ghostCall ("cursorAt", "cursor", true,  [curNode]  (const juce::var& v) { *curNode = v["cursor"].toString(); });
            now ([this, before] { *before = { getS (bp (3, "freq")), getS (bp (3, "gain")), (double) enabledCount() }; });
            ghostCall ("pressAt", "done", false, [] (const juce::var&) {});
            steps.push_back (sleep (200.0));
            now ([this, curGhost, curNode, before]
            {
                auto d = obj(); auto* o = d.getDynamicObject();
                o->setProperty ("cursorOnGhost", *curGhost); o->setProperty ("cursorOnNode", *curNode);
                o->setProperty ("b03 freq / gain before", juce::String ((*before)[0], 3) + " / " + juce::String ((*before)[1], 3));
                o->setProperty ("b03 freq / gain after", juce::String (getS (bp (3, "freq")), 3) + " / " + juce::String (getS (bp (3, "gain")), 3));
                o->setProperty ("enabled before / after", juce::String ((int) (*before)[2]) + " / " + juce::String (enabledCount()));
                verdict ("E-dyn-ghost", "hover: no 'grab' on the ghost (not a handle), 'grab' on the node (control)", *curGhost != "grab" && *curNode == "grab", d);
                verdict ("E-dyn-ghost", "a press on the ghost goes to the plot: b03 unchanged, a new band created there",
                         std::abs (getS (bp (3, "freq")) - (*before)[0]) < 1e-6 && std::abs (getS (bp (3, "gain")) - (*before)[1]) < 1e-6
                         && enabledCount() == (int) (*before)[2] + 1, d);
                for (int b = 1; b <= 24; ++b) if (b != 3 && b != 5 && b != 7) setB (bp (b, "enabled"), false);
            });
            steps.push_back (sleep (200.0));
        }

        // ── frame B: b03 selected (polish 1) ─────────────────────────────────
        call ("clickChip", { 3 }, "chip");
        steps.push_back (sleep (250.0));
        frameCall ("B", xs, [this, ex] (const juce::var& f)
        {
            auto& e = *ex;
            const auto a3 = arcsAt (f, e["x3"], e["y3"]), a7 = arcsAt (f, e["x7"], e["y7"]);
            const double r3 = nodeR (a3, 3), r7 = nodeR (a7, 7);
            const auto d3 = dynRings (a3, 3, r3), d7 = dynRings (a7, 7, r7);
            double selR = -1;
            for (auto& o : a3) if (o.k == "s" && inkIs (o.style, 1.0) && std::abs (o.lw - 1.2) < 1e-6) selR = o.r;
            auto d = obj(); auto* o = d.getDynamicObject();
            o->setProperty ("nodeR3", r3); o->setProperty ("selRingR", selR);
            o->setProperty ("dynRingR3", d3.size() == 1 ? d3[0].r : -1.0); o->setProperty ("dynRingR7", d7.size() == 1 ? d7[0].r : -1.0);
            o->setProperty ("gap", d3.size() == 1 ? d3[0].r - selR : -1.0);
            verdict ("E-dyn-sel", "b03 selected: node r 11.5, ink selection ring r + 3, one dyn ring at r + 5.5 (2.5 px outside the selection ring)",
                     r3 == 11.5 && std::abs (selR - 14.5) < 1e-6 && d3.size() == 1 && std::abs (d3[0].r - 17.0) < 1e-6 && d3[0].r - selR >= 2.4, d);
            verdict ("E-dyn-sel", "b07 unselected: its dyn ring stays at r + 4.5", r7 == 10.0 && d7.size() == 1 && std::abs (d7[0].r - 14.5) < 1e-6, d);
        });

        // ── E-dyn-halo (polish 3): b03 selected and listened ────────────────
        call ("latchOn", {}, "done");
        steps.push_back (sleep (250.0));
        frameCall ("H", xs, [this, ex] (const juce::var& f)
        {
            auto& e = *ex;
            const auto a3 = arcsAt (f, e["x3"], e["y3"]);
            const double r3 = nodeR (a3, 3);
            const auto d3 = dynRings (a3, 3, r3);
            const ArcOp* halo = nullptr;
            for (auto& o : a3) if (o.k == "s" && pigIs (o.style, 3, 0.55) && std::abs (o.lw - 1.2) < 1e-6) halo = &o;
            const double dr = d3.size() == 1 ? d3[0].r : -1.0;
            bool clipOk = false;
            if (halo != nullptr && halo->clip.isObject() && halo->clip["rule"].toString() == "evenodd")
            {
                juce::Array<double> rs;
                if (auto* a = halo->clip["radii"].getArray()) for (auto& v : *a) rs.add ((double) v);
                clipOk = rs.size() == 2 && rs.contains (dr + 1.0) && rs.contains (dr - 1.0) && (bool) halo->clip["rect"];
            }
            auto d = obj(); auto* o = d.getDynamicObject();
            o->setProperty ("listenBand", proc->listenBand.load());
            o->setProperty ("haloR", halo ? halo->r : -1.0); o->setProperty ("haloSeq", halo ? halo->seq : -1);
            o->setProperty ("ringR", dr); o->setProperty ("ringSeq", d3.size() == 1 ? d3[0].seq : -1);
            o->setProperty ("haloClip", halo ? halo->clip : juce::var());
            verdict ("E-dyn-halo", "vacuity: listening to b03 (listenBand 2), the halo (pigment 0.55, 1.2 px) and the dyn ring found",
                     proc->listenBand.load() == 2 && halo != nullptr && d3.size() == 1, d);
            verdict ("E-dyn-halo", "the dyn ring is painted after (above) the halo", halo != nullptr && d3.size() == 1 && d3[0].seq > halo->seq, d);
            verdict ("E-dyn-halo", "the halo is clipped out of the ring's annulus (even-odd: plot rect, ring r +- 1)", clipOk, d);
        });
        call ("clickEl", { "#btn-listen" }, "done");     // latch off
        addNative ("d5-ls1", "setListenBand", { 0 }, [] (const juce::var&) {});
        steps.push_back (sleep (200.0));

        // ── E-dyn-live (b): the offset moving, 60 Hz repaint ────────────────
        {
            auto e0 = std::make_shared<size_t> (0);
            auto t0 = std::make_shared<double> (0.0);
            const auto tag = "lw-" + juce::String (jsTag++);
            now ([this, e0, t0] { ampLfo.start (feeder, -12.0, 7.0, 1.0); *e0 = emits.size(); *t0 = nowMs(); });   // level -22 ... -8 dB: over -2 ... +12
            steps.push_back (sleep (300.0));
            now ([this, e0, t0] { *e0 = emits.size(); *t0 = nowMs(); });
            steps.push_back ([this, tag, ex]
            {
                keyed.erase ("liveWatch:" + tag);
                const int* c = kPig5[2];
                js ("window.__bench.liveWatch('" + tag + "',3000," + juce::String ((*ex)["x3off"]) + ",[" + juce::String (c[0]) + ","
                    + juce::String (c[1]) + "," + juce::String (c[2]) + "],0.95);");
                return true;
            });
            steps.push_back (waitFor ("liveWatch:" + tag, 9000.0, true));
            now ([this, tag, e0, t0]
            {
                ampLfo.stop();
                const auto v = keyed.count ("liveWatch:" + tag) ? keyed["liveWatch:" + tag].second : juce::var();
                std::vector<double> iv; double last = -1; int n = 0;
                for (size_t i = *e0; i < emits.size(); ++i)
                    if (emits[i].bands.contains (2) && emits[i].t >= *t0 + 100.0 && emits[i].t <= *t0 + 2900.0)
                    { if (last >= 0) iv.push_back (emits[i].t - last); last = emits[i].t; ++n; }
                const auto s = statsVar (iv);
                const int draws = v["draws"], withLine = v["withLine"], changed = v["changed"];
                const double span = (double) v["yMax"] - (double) v["yMin"];
                auto d = obj(); auto* o = d.getDynamicObject();
                o->setProperty ("page", v); o->setProperty ("cppEmitsB03", s);
                verdict ("E-dyn-live", "C++ emits b03 at the 60 Hz timer while the offset moves: n >= 100 in 2.8 s, median interval <= 20 ms",
                         n >= 100 && (double) s["median"] <= 20.0, d);
                const int eqB = v["eqWithBand"];
                verdict ("E-dyn-live", "the page repaints the live curve with the packets: >= 150 draws in 3 s, the live line in >= 90 %, >= 100 b03 packets, its y moved on >= 90 % of them, over >= 20 px",
                         draws >= 150 && withLine >= (int) (0.9 * draws) && eqB >= 100 && changed >= (int) (0.9 * eqB) && span >= 20.0, d);
            });
        }

        // ── E-dyn-off ────────────────────────────────────────────────────────
        call ("clickChip", { 3 }, "chip");
        for (int t = 0; t < 8; ++t)
        {
            now ([this, t] { setIndex (bp (3, "type"), t); });
            steps.push_back (sleep (150.0));
            jsCall5 ("dynRow", "dynRow", {}, [this, t] (const juce::var& v)
            {
                const bool gain = t == 0 || t == 1 || t == 2 || t == 7;
                bool ok = (double) v["rowH"] > 30.0 && v["rowDisplay"].toString() != "none" && v["rowVis"].toString() != "hidden"
                       && v["loz"].toString() == "03";
                juce::Array<juce::var> all;
                if (auto* a = v["fields"].getArray()) all.addArray (*a);
                all.add (v["auto"]);
                for (auto& fl : all)
                {
                    ok = ok && (bool) fl["visible"] && (bool) fl["off"] == ! gain && fl["aria"].toString() == (gain ? "false" : "true");
                    if (! fl.hasProperty ("text")) ok = false;
                }
                if (auto* a = v["fields"].getArray())
                    for (auto& fl : *a) ok = ok && ((fl["text"].toString() == juce::String::fromUTF8 ("\xe2\x80\x94")) == ! gain);
                verdict ("E-dyn-off", "type " + juce::String (t) + (gain ? " (gain): row 2 enabled, values shown" : " (gainless): row 2 visible, hatched .off, aria-disabled, \xe2\x80\x94"), ok, v);
            });
        }
        now ([this] { setIndex (bp (3, "type"), 0); });
        steps.push_back (sleep (150.0));

        // ── E-dyn-auto ───────────────────────────────────────────────────────
        {
            const auto norm = [] (juce::String s) { return s.replace (juce::String::fromUTF8 ("\xe2\x88\x92"), "-").replace (juce::String::fromUTF8 ("\xc2\xa0"), " ").trim()
                                                             .replace ("  ", " "); };
            const auto check = [this, norm] (const juce::String& name, bool reapply, bool wantRel)
            {
                jsCall5 ("fieldText", "fieldText", { juce::var ("field-dyn_threshold"), juce::var (reapply) }, [this, name, norm, wantRel] (const juce::var& v)
                {
                    auto* p = param (bp (3, "dyn_threshold"));
                    const auto host = norm (p->getText (p->getValue(), 64));
                    const auto page = norm (v["fv"].toString() + " " + v["u"].toString());
                    auto d = obj(); auto* o = d.getDynamicObject();
                    o->setProperty ("page", page); o->setProperty ("host", host); o->setProperty ("unitI18n", v["unitI18n"]);
                    o->setProperty ("auto", getB (bp (3, "dyn_auto"))); o->setProperty ("unitRightAfterReapply", v["uSync"]);
                    // The unit's label binding follows Auto too: a stale 'unit.dbRel' binding
                    // rewrites "dB" to "dB rel" at every language apply until the next render.
                    const bool bindingOk = (v["unitI18n"].toString() == "unit.dbRel") == wantRel;
                    const bool syncOk = v["uSync"].isVoid() || v["uSync"].toString().endsWith ("rel") == wantRel;
                    verdict ("E-dyn-auto", name, page == host && host.endsWith ("rel") == wantRel && page.endsWith ("rel") == wantRel && bindingOk && syncOk, d);
                });
            };
            now ([this] { setS (bp (3, "dyn_threshold"), -24.0); setB (bp (3, "dyn_auto"), false); });
            steps.push_back (sleep (200.0));
            check ("Auto off: \"-24.0 dB\", page = host", false, false);
            now ([this] { setB (bp (3, "dyn_auto"), true); });
            steps.push_back (sleep (200.0));
            check ("Auto on (host): \"+6.0 dB rel\", page = host", false, true);
            check ("Auto on, after a language re-apply: still rel", true, true);
            now ([this] { setB (bp (3, "dyn_auto"), false); });
            steps.push_back (sleep (200.0));
            check ("Auto off again: \"-24.0 dB\"", false, false);
            check ("Auto off, after a language re-apply: the suffix stays \"dB\" (no stale rel binding)", true, false);
        }

        addDynFpsRows();
    }

    //==========================================================================
    // E-dyn-fps two-tier (Taylor's call, 2026-11-17):
    //   E-dyn-fps8   8 armed bands moving (4 Bells, 2 Low / 2 High Shelves at
    //                24 / 36 / 48 dB/oct, one Mid), 1600 x 1000, Pre+Post on
    //                noise, the 3.3 node drag: the E-fps line (17.5 / 25 ms).
    //   E-dyn-fps24  the 24-band 96 dB/oct stress case: no regression against
    //                the W5 page (bounds below, from repeated reference runs).
    // Both record the drag's rAF intervals and draw() times (dragFor), and a
    // liveness check that the armed bands really were re-sent during it.
    //==========================================================================
    // W5-reference bounds for E-dyn-fps24 (execute/w5b/fps-tier/summary.json): the
    // W5 page (4754ea0c) read rAF median 20 - 22 ms and p99 26 - 28 ms over 6 runs
    // alternated with this page (26 - 29 ms with the two earlier reference runs).
    // Bound = the worst reference reading + the reference's own run-to-run spread:
    // median 22 + 2 = 24 ms, p99 29 + 3 = 32 ms. Tighter than one 60 Hz frame on
    // purpose: the planted control (draw() twice a frame) must fail it.
    static constexpr double kFps24MedianMs = 24.0, kFps24P99Ms = 32.0;

    void fpsScene (bool eight)
    {
        neutral();
        if (eight)
        {
            // b05 ... b12: b, type, Hz, dB, Q, slope index, placement, range, attack, release, threshold
            // W6: b10 (High Shelf 6 kHz) read the broadband noise ~24 dB over -45 at
            // every LFO phase, so its offset pinned at -6 (live span 0.0 dB, 7 of 8
            // moving). Its threshold is -24 dB, inside the LFO's swing.
            struct B { int b, type; double hz, db, q; int slope, place; double range, atk, rel, thr; };
            static const B bs[8] = { { 5, 1, 90.0, 3.0, 0.71, 3, 0, -6.0, 10.0, 80.0, -45.0 },     // Low Shelf 24 dB/oct
                                     { 6, 0, 220.0, -3.0, 1.2, 1, 0, -6.0, 5.0, 60.0, -45.0 },     // Bell
                                     { 7, 0, 650.0, 2.0, 1.0, 1, 3, -8.0, 5.0, 60.0, -45.0 },      // Bell, Mid
                                     { 8, 1, 400.0, -2.0, 0.71, 4, 0, 6.0, 10.0, 80.0, -45.0 },    // Low Shelf 36 dB/oct
                                     { 9, 0, 2500.0, -4.0, 2.0, 1, 0, -9.0, 2.0, 40.0, -45.0 },    // Bell
                                     { 10, 2, 6000.0, 3.0, 0.71, 5, 0, -6.0, 2.0, 40.0, -24.0 },   // High Shelf 48 dB/oct
                                     { 11, 0, 7500.0, 0.0, 3.0, 1, 0, -10.0, 1.0, 30.0, -45.0 },   // Bell (de-ess style)
                                     { 12, 2, 12000.0, 2.0, 0.71, 3, 0, -6.0, 2.0, 40.0, -45.0 } }; // High Shelf 24 dB/oct
            for (const auto& x : bs)
            {
                bandSet (x.b, x.type, x.hz, x.db, x.q, x.place);
                setIndex (bp (x.b, "slope"), x.slope);
                setS (bp (x.b, "dyn_threshold"), x.thr);
                setS (bp (x.b, "dyn_attack"), x.atk); setS (bp (x.b, "dyn_release"), x.rel);
            }
        }
        else
        {
            static const int types[4] = { 0, 1, 2, 7 };
            for (int b = 1; b <= 24; ++b)
            {
                bandSet (b, types[b % 4], 30.0 * std::pow (600.0, (b - 1) / 23.0), (b % 2 ? 4.0 : -4.0), 1.0, b % 5);
                setIndex (bp (b, "slope"), 7);
                setS (bp (b, "dyn_threshold"), -45.0);
                setS (bp (b, "dyn_attack"), 2.0);  setS (bp (b, "dyn_release"), 20.0);
            }
        }
    }

    void armScene (bool eight)
    {
        if (eight)
        {
            static const double ranges[8] = { -6.0, -6.0, -8.0, 6.0, -9.0, -6.0, -10.0, -6.0 };
            for (int i = 0; i < 8; ++i) setS (bp (5 + i, "dyn_range"), ranges[i]);
        }
        else
            for (int b = 1; b <= 24; ++b) setS (bp (b, "dyn_range"), -12.0);
    }

    void addFpsTier (bool eight)
    {
        const juce::String row = eight ? "E-dyn-fps8" : "E-dyn-fps24";
        const int nArmed = eight ? 8 : 24;
        now ([this, eight] { fpsScene (eight); feedStart (48000.0, 512, 2); feedNoise (0.1); ampLfo.start (feeder, -20.0, 14.0, 2.0); });
        clickMode (3);
        addNative ("dynfps-size" + row, "resizeEditor", { 1600, 1000 }, [] (const juce::var&) {});
        steps.push_back (sleep (800.0));
        readGeom();
        jsCall5 ("light", "done", { juce::var (true) }, [] (const juce::var&) {});
        // Recorded, not gated: the same scene UNARMED (range 0), the same drag.
        scriptedDrag ("ref" + row, 5000.0, [this, row] (const juce::var& r) { put (row, "unarmedReference", r); });
        now ([this, eight] { armScene (eight); });
        steps.push_back (sleep (800.0));
        auto e0 = std::make_shared<size_t> (0);
        auto t0 = std::make_shared<double> (0.0);
        now ([this, e0, t0] { *e0 = emits.size(); *t0 = nowMs(); });
        scriptedDrag (row, 5000.0, [this, e0, t0, eight, row, nArmed] (const juce::var& r)
        {
            std::vector<double> iv; std::set<int> bandsSeen;
            std::array<float, 24> lo, hi; lo.fill (1.0e9f); hi.fill (-1.0e9f);
            for (size_t i = *e0 + 1; i < emits.size(); ++i)
                if (emits[i - 1].t >= *t0 + 200.0 && emits[i].t <= *t0 + 4800.0)
                {
                    iv.push_back (emits[i].t - emits[i - 1].t);
                    for (int b : emits[i].bands) bandsSeen.insert (b);
                    for (size_t k = 0; k < 24; ++k) { lo[k] = std::min (lo[k], emits[i].live[k]); hi[k] = std::max (hi[k], emits[i].live[k]); }
                }
            const auto s = statsVar (iv);
            auto d = obj(); auto* o = d.getDynamicObject();
            o->setProperty ("drag", r); o->setProperty ("emits", s); o->setProperty ("bandsInEmits", (int) bandsSeen.size());
            juce::Array<juce::var> seenList; for (int b : bandsSeen) seenList.add (b);   // 0-based band indices
            o->setProperty ("bandsSeen", seenList);
            // Engine truth: each armed band's live-offset span (max - min) over the drag
            // window, read at every emit. A band whose span is < 0.5 dB did not move
            // (it can still be re-sent: b12 is the dragged band). E-dyn-fps8 gates on it.
            const int first = eight ? 4 : 0;
            int moving = 0; juce::Array<juce::var> spans;
            for (int k = first; k < first + nArmed; ++k)
            {
                const double span = hi[(size_t) k] >= lo[(size_t) k] ? (double) (hi[(size_t) k] - lo[(size_t) k]) : 0.0;
                spans.add (std::round (span * 100.0) / 100.0);
                if (span >= 0.5) ++moving;
            }
            o->setProperty ("liveSpanDb", spans); o->setProperty ("bandsMoving", moving);
            put (row, "drawMedianMs", r["drawMedian"]); put (row, "drawP99Ms", r["drawP99"]);
            put (row, "rafMedianMs", r["median"]); put (row, "rafP99Ms", r["p99"]);
            if (eight)   // W6: all 8 re-sent AND all 8 offsets moving (b10 re-voiced so it no longer pins at its range)
                verdict (row, "liveness: all 8 armed bands re-sent during the drag and every live offset moves >= 0.5 dB, emits median <= 20 ms",
                         (int) bandsSeen.size() >= nArmed && moving == nArmed && (int) s["n"] > 100 && (double) s["median"] <= 20.0, d);
            else
                verdict (row, "liveness: >= " + juce::String (nArmed - 1) + " of the " + juce::String (nArmed) + " armed bands re-sent during the drag, emits median <= 20 ms",
                         (int) bandsSeen.size() >= nArmed - 1 && (int) s["n"] > 100 && (double) s["median"] <= 20.0, d);
            if (eight)
                verdict (row, "the E-fps line (3.3) with 8 armed bands moving: rAF median <= 17.5 ms, p99 <= 25 ms",
                         (int) r["n"] > 200 && (double) r["median"] <= 17.5 && (double) r["p99"] <= 25.0, d);
            else
                verdict (row, "no regression vs the W5 page (24-band stress): rAF median <= " + juce::String (kFps24MedianMs, 1)
                              + " ms, p99 <= " + juce::String (kFps24P99Ms, 1) + " ms",
                         (int) r["n"] > 150 && (double) r["median"] <= kFps24MedianMs && (double) r["p99"] <= kFps24P99Ms, d);
        });
        jsCall5 ("light", "done", { juce::var (false) }, [] (const juce::var&) {});
        now ([this] { ampLfo.stop(); feeder.stop(); refModel->poll(); });
        addNative ("dynfps-back" + row, "resizeEditor", { 960, 600 }, [] (const juce::var&) {});
        now ([this] { neutral(); });
        clickMode (2);
        steps.push_back (sleep (300.0));
        readGeom();
    }

    void addDynFpsRows()
    {
        addFpsTier (true);
        addFpsTier (false);
    }
