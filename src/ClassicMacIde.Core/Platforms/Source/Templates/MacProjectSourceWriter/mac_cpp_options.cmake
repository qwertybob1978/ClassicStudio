
target_compile_options(/*@APP_NAME@*/ PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-std=c++98 -fno-exceptions -fno-rtti -fcheck-new>)
set_target_properties(/*@APP_NAME@*/ PROPERTIES LINKER_LANGUAGE C)
