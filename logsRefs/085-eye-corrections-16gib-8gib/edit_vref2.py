"""edit_vref2.py TREE: after edit_rxfill.py. RX Vref search with two bursts; also measures with one burst, as before, and says when that one is false."""
import sys, pathlib
f = pathlib.Path(sys.argv[1]) / "drivers/ram/spacemit/k1_ddr_eye.c"; s = f.read_text()
def one(a, b, i=0):
    global s
    j = s.index(a, i); s = s[:j] + b + s[j + len(a):]; return j
i = s.index("static u32 k1_eye_train_rx_vref(")
j = one("K1_EYE_COARSE_W, false);", "32, false);", i)
one("			if (width[step] > win_best) {", '''			const u32 w1 = k1_eye_min_width(mem, ddr, fp, 0, b0, 2,
							K1_BYTE_RX_DQ, K1_RX_DLY_MASK, 32,
							K1_EYE_COARSE_W, false);

			if (w1 > width[step] + 3)
				printf("FALSE WINDOW fp%u sub %u step %u: one burst %u, two bursts %u\\n",
				       fp, sub, step, w1, width[step]);
			if (width[step] > win_best) {''', j)
f.write_text(s); print("vref2 edited")
