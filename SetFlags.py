Import("env")
Import("projenv")

for e in [env, projenv, DefaultEnvironment()]:
    e.Append(
        CCFLAGS=[
            "-mfloat-abi=soft",
            "-mfpu=fpv4-sp-d16",
        ],
        LINKFLAGS=[
            "-mfloat-abi=soft",
            "-mfpu=fpv4-sp-d16",
        ]
    )