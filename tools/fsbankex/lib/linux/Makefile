ifeq (${CPU}, x64)
    CXXFLAGS        += -m64
    SUFFIX          := 64
else
    override CPU     = x86
    CXXFLAGS        += -m32
endif

ifeq (${CONFIG}, Debug)
    CXXFLAGS        += -g -O0
    DEFINES         += -DFMOD_DEBUG
    SUFFIX          := D${SUFFIX}
else
    CXXFLAGS        += -O2
    DEFINES         += -DNDEBUG
    override CONFIG  = Release
endif

DEFINES             += -D__FSBANK_LIB -DFMOD_USE_GETGLOBALS -DFMOD_CELT_ENCODER
CXXFLAGS            += -fpic -fno-rtti -fno-exceptions -MMD
ARFLAGS              = r

CXX                  = g++ ${CXXFLAGS} ${DEFINES}
AR                   = ar ${ARFLAGS}

SRCDIR_FSBANKLIB     = ../src
SRCDIR_FMOD          = ../../../../src
SRCDIR_PLATFORM      = ../../../../linux/src
SRCDIR_DLMALLOC      = ../../../../lib/dlmalloc
SRCDIR_IMAADPCM      = ../lib/imaadpcm/src

INCLUDE_FSBANKLIB    = -I${SRCDIR_FSBANKLIB}
INCLUDE_FMOD         = -I${SRCDIR_FMOD}
INCLUDE_PLATFORM     = -I${SRCDIR_PLATFORM}
INCLUDE_DLMALLOC     = -I${SRCDIR_DLMALLOC}
INCLUDE_OGGVORBIS    = -I../lib/vorbis/libvorbis-1.3.2/include -I../lib/vorbis/libogg-1.3.0/include

OBJDIR               = _builds/${CONFIG}/${CPU}

FSBANKLIB_NAME       = fsbankex
FSBANKLIB_INC_DIR    = ../../../../linux/version/tools/fsbanklib
FSBANKLIB_LIB_DIR    = ${FSBANKLIB_INC_DIR}
FSBANKLIB_LIB_PATH   = ${FSBANKLIB_LIB_DIR}/lib${FSBANKLIB_NAME}${SUFFIX}.a
 
FSBANKLIB_OBJS = \
    ${OBJDIR}/fsbank_analyser.o \
    ${OBJDIR}/fsbank_cache.o \
    ${OBJDIR}/fsbank.o \
    ${OBJDIR}/fsbank_decoder.o \
    ${OBJDIR}/fsbank_dispatcher.o \
    ${OBJDIR}/fsbank_dispatchjob.o \
    ${OBJDIR}/fsbank_dsp_convert.o \
    ${OBJDIR}/fsbank_dsp_lowpass.o \
    ${OBJDIR}/fsbank_dsp_resampler.o \
    ${OBJDIR}/fsbank_encoder_celt.o \
    ${OBJDIR}/fsbank_encoder_vorbis.o \
    ${OBJDIR}/fsbank_encoder.o \
    ${OBJDIR}/fsbank_encoder_imaadpcm.o \
    ${OBJDIR}/fsbank_encoder_mpeg.o \
    ${OBJDIR}/fsbank_encoder_mpeg_layer2.o \
    ${OBJDIR}/fsbank_encoder_mpeg_layer3.o \
    ${OBJDIR}/fsbank_encoder_pcm.o \
    ${OBJDIR}/fsbank_file.o \
    ${OBJDIR}/fsbank_file_disk.o \
    ${OBJDIR}/fsbank_file_memory.o \
    ${OBJDIR}/fsbank_logmanager.o \
    ${OBJDIR}/fsbank_md5hash.o \
    ${OBJDIR}/fsbank_misc.o \
    ${OBJDIR}/fsbank_platform_compat.o \
    ${OBJDIR}/fsbank_rawsound.o \
    ${OBJDIR}/fsbank_system.o \
    ${OBJDIR}/fsbank_writer_fsb4.o \
    ${OBJDIR}/fsbank_writer_fsb5.o \

FMOD_DSP_OBJS = \
    ${OBJDIR}/fmod_dsp_resampler_spline.o \
    
FMOD_KERNEL_OBJS = \
    ${OBJDIR}/fmod_debug.o \
    ${OBJDIR}/fmod_globals.o \
    ${OBJDIR}/fmod_memory.o \
    ${OBJDIR}/fmod_string.o \
    ${OBJDIR}/fmod_stringw.o \
    ${OBJDIR}/fmod_thread.o \
    ${OBJDIR}/fmod_time.o \
    
FMOD_PLATFORM_OBJS = \
    ${OBJDIR}/fmod_os_net.o \
    ${OBJDIR}/fmod_os_misc.o \
    
DLMALLOC_OBJS = \
    ${OBJDIR}/dlmalloc.o \
    
IMAADPCM_OBJS = \
    ${OBJDIR}/imaadpcm.o \
    
OBJS = \
    ${FSBANKLIB_OBJS} \
    ${FMOD_DSP_OBJS} \
    ${FMOD_KERNEL_OBJS} \
    ${FMOD_PLATFORM_OBJS} \
    ${DLMALLOC_OBJS} \
    ${IMAADPCM_OBJS} \
    
INTERFACE_HEADERS = \
    ${FSBANKLIB_INC_DIR}/fsbank.h \
    ${FSBANKLIB_INC_DIR}/fsbank_errors.h \

OUTPUT_DIRS = $(sort $(dir ${OBJS})) ${FSBANKLIB_LIB_DIR}

${OBJDIR}/%.o: ${SRCDIR_FSBANKLIB}/%.cpp
	$(info C++ Compiling $<)
	@${CXX} -o $@ ${INCLUDE_FSBANKLIB} ${INCLUDE_FMOD} ${INCLUDE_OGGVORBIS} -c $<

${OBJDIR}/%.o: ${SRCDIR_FMOD}/%.cpp
	$(info C++ Compiling $<)
	@${CXX} -o $@ ${INCLUDE_FMOD} -c $<

${OBJDIR}/%.o: ${SRCDIR_PLATFORM}/%.cpp
	$(info C++ Compiling $<)
	@${CXX} -o $@ ${INCLUDE_PLATFORM} ${INCLUDE_FMOD} -c $<

${OBJDIR}/%.o: ${SRCDIR_DLMALLOC}/%.cpp
	$(info C++ Compiling $<)
	@${CXX} -o $@ ${INCLUDE_DLMALLOC} ${INCLUDE_FMOD} -c $<

${OBJDIR}/%.o: ${SRCDIR_IMAADPCM}/%.cpp
	$(info C++ Compiling $<)
	@${CXX} -o $@ ${INCLUDE_FMOD} -c $<

$(info ----------------------------------------------------------)
$(info ${CONFIG} for ${CPU})
$(info ----------------------------------------------------------)    
    
all: ${OUTPUT_DIRS} ${INTERFACE_HEADERS} ${FSBANKLIB_LIB_PATH}
	$(info Done.)

${OUTPUT_DIRS}: 
	@mkdir -p $@

${FSBANKLIB_INC_DIR}/%: ${SRCDIR_FSBANKLIB}/%
	cp -f $< $@

${FSBANKLIB_LIB_PATH}: ${OBJS}
	$(info Archiving $@)
	@${AR} -o $@ $^
    
-include ${OBJS:%.o=%.d}

clean:
	$(info Deleting object files)
	@-rm -f ${OBJS}
	$(info Deleting dependency files)
	@-rm -f ${OBJS:%.o=%.d}

realclean: clean
	$(info Deleting lib file)
	@-rm -f ${FSBANKLIB_LIB_PATH}
	$(info Deleting interface headers)
	@-rm -f ${INTERFACE_HEADERS}
