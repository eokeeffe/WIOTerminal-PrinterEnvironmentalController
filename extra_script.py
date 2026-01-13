Import("env")
env.Append(
    CCFLAGS=[
        "-mfloat-abi=softfp", # or softfp
        "-mfpu=fpv4-sp-d16"
    ],
    LINKFLAGS=[
        "-mfloat-abi=softfp", # or softp
        "-mfpu=fpv4-sp-d16"
   ]
)