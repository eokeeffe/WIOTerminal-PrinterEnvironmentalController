Import("env")

# Force every single compiler call to use softfp
env.Append(CCFLAGS=["-mfloat-abi=softfp", "-mfpu=fpv4-sp-d16"])
env.Append(LINKFLAGS=["-mfloat-abi=softfp", "-mfpu=fpv4-sp-d16"])