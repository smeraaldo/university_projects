CXXFLAGS = -std=c++23 -O2 -Wall -Wextra
CXXPCFLAGS = -Wno-experimental-header-units --precompile
CXXHFLAGS = -Wno-pragma-system-header-outside-header -xc++-system-header
CXX = clang++

MODULE_PATH = .

HEADERS = iostream string sstream exception regex vector map memory
MODULES = reading
TARGETS = text_moths

.PHONY = all clean
all: $(TARGETS)

$(HEADERS:%=%.pch): %:
	$(CXX) $(CXXFLAGS) $(CXXPCFLAGS) $(CXXHFLAGS) $(basename $@) -o $@

texts.pcm: texts.cppm iostream.pch string.pch vector.pch exception.pch map.pch memory.pch moth.pcm
	$(CXX) $(CXXFLAGS) $(CXXPCFLAGS) -fprebuilt-module-path=$(MODULE_PATH) \
	-fmodule-file=iostream.pch \
	-fmodule-file=string.pch \
	-fmodule-file=vector.pch \
	-fmodule-file=exception.pch \
	-fmodule-file=map.pch \
	-fmodule-file=memory.pch \
	-fmodule-file=moth=moth.pcm \
	$< -o $@

texts.o: texts.pcm
	$(CXX) $(CXXFLAGS) -fprebuilt-module-path=$(MODULE_PATH) -c $< -o $@

moth.pcm: moth.cppm string.pch
	$(CXX) $(CXXFLAGS) $(CXXPCFLAGS) -fprebuilt-module-path=$(MODULE_PATH) \
	-fmodule-file=string.pch \
	$< -o $@

moth.o: moth.pcm
	$(CXX) $(CXXFLAGS) -fprebuilt-module-path=$(MODULE_PATH) -c $< -o $@

line_reader.pcm: line_reader.cppm iostream.pch string.pch vector.pch exception.pch texts.pcm
	$(CXX) $(CXXFLAGS) $(CXXPCFLAGS) -fprebuilt-module-path=$(MODULE_PATH) \
	-fmodule-file=iostream.pch \
	-fmodule-file=string.pch \
	-fmodule-file=vector.pch \
	-fmodule-file=exception.pch \
	-fmodule-file=regex.pch \
	-fmodule-file=texts=texts.pcm \
	$< -o $@

line_reader.o: line_reader.pcm
	$(CXX) $(CXXFLAGS) -fprebuilt-module-path=$(MODULE_PATH) -c $< -o $@

text_moths.o: text_moths.cpp texts.pcm regex.pch iostream.pch line_reader.pcm
	$(CXX) $(CXXFLAGS) -Wno-experimental-header-units -fprebuilt-module-path=$(MODULE_PATH) \
	-fmodule-file=iostream.pch \
	-fmodule-file=texts=texts.pcm \
	-c $< -o $@
# $(CXX) $(CXXFLAGS) -fprebuilt-module-path=$(MODULE_PATH) -c $< -o $@.o

text_moths: text_moths.o texts.o line_reader.o moth.o
	$(CXX) $^ -o $@


clean:
	rm -f *.pch *.pcm *.o text_moths
