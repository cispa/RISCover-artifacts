OUT := out
PDF := $(OUT)/result_table.pdf

pdf: $(PDF)

$(PDF): result_table.tex results_sequence_gen_eval.json results_sequence_gen_eval_weighted.json
	mkdir -p $(OUT)
	cd $(OUT) && python ../create_table.py ../results_sequence_gen_eval.json ../results_sequence_gen_eval_weighted.json
	cd $(OUT) && latexmk -C ../result_table.tex && latexmk ../result_table.tex

clean:
	rm -rf $(OUT)
