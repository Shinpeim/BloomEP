CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra
.PHONY: test demo au vst3 doctor
out/%: %.cpp Engine.h Cabinet.h
	@mkdir -p out
	$(CXX) $(CXXFLAGS) $< -o $@
out/test: Presets.h Baseline.h
out/motion_test: FlowPreview.h
test: out/test out/verify out/motion_test
	./out/test
	./out/verify
	./out/motion_test
demo: out/motion
	./out/motion >out/motion.raw
	ffmpeg -y -loglevel error -f f32le -ar 48000 -ac 2 -i out/motion.raw out/BloomEP-Motion.wav
au vst3:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build --target $(if $(filter au,$@),BloomEP_AU,BloomEP_VST3) --parallel 4
doctor:
	@git --version
	@$(CXX) --version | head -1
	@for tool in gh cmake ffmpeg; do command -v $$tool || echo "$$tool missing"; done
	@gh api user --jq .login
	@git remote -v
