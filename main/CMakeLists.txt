# 收集所有生成的源文件
file(GLOB_RECURSE GENERATED_SRCS "../generated/*.c")

idf_component_register(SRCS "main.c" "i2c_pca9557.c" "lcd.c" "mylvgl.c" "mp3_player.c"
                    ${GENERATED_SRCS}
                    INCLUDE_DIRS "." "../custom" "../generated")
