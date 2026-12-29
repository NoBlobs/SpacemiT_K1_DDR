"""edit_rxfill.py TREE: after edit_dm.py. The RX search confirms its edges with K1_EYE_FINE_W words but filled only `words`; the rest was left by the WL step,
and an MR14 write in between moves the data on the 16 GiB board. Report what is left there, then fill all that is checked."""
import sys, pathlib
f = pathlib.Path(sys.argv[1]) / "drivers/ram/spacemit/k1_ddr_eye.c"; s = f.read_text()
i = s.index("static void k1_eye_train_byte("); a = "	if (!rewrite)\n		k1_eye_fill(mem, words, 0);\n"; j = s.index(a, i); assert j - i < 600
b = '''	if (!rewrite) {
		u32 old = 0;

		for (u32 k = words; k < K1_EYE_FINE_W; k++)
			old += k1_dram_r32(mem, k) != k1_eye_pat(k, 0);
		k1_log(env, "indep: fp%u cs%u %s b%u words left wrong before the fill: %u of %u\\n",
		       fp, cs, tag, b, old, K1_EYE_FINE_W - words);
		k1_eye_fill(mem, max(words, K1_EYE_FINE_W), 0);
	}
'''
f.write_text(s[:j] + b + s[j + len(a):]); print("edited")
