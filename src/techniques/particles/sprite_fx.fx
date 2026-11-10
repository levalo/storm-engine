technique sprite_fx_add
{
    pass p0
    {
        ZEnable = true;
        ZWriteEnable = false;
        FogEnable = false;
        Lighting = false;
        CullMode = none;
        AlphaTestEnable = false;
        AlphaBlendEnable = true;
        SrcBlend = srcalpha;
        DestBlend = one;
        TexCoordIndex[0] = 0;
        ColorOp[0] = modulate;
        ColorArg1[0] = texture;
        ColorArg2[0] = diffuse;
        AlphaOp[0] = selectarg2;
        AlphaArg2[0] = diffuse;
        ColorOp[1] = disable;
        AlphaOp[1] = disable;
    }
}

technique sprite_fx_add_top
{
    pass p0
    {
        ZEnable = false;
        ZWriteEnable = false;
        FogEnable = false;
        Lighting = false;
        CullMode = none;
        AlphaTestEnable = false;
        AlphaBlendEnable = true;
        SrcBlend = srcalpha;
        DestBlend = one;
        TexCoordIndex[0] = 0;
        ColorOp[0] = modulate;
        ColorArg1[0] = texture;
        ColorArg2[0] = diffuse;
        AlphaOp[0] = selectarg2;
        AlphaArg2[0] = diffuse;
        ColorOp[1] = disable;
        AlphaOp[1] = disable;
    }
}

technique sprite_fx_alpha
{
    pass p0
    {
        ZEnable = true;
        ZWriteEnable = false;
        FogEnable = false;
        Lighting = false;
        CullMode = none;
        AlphaTestEnable = false;
        AlphaBlendEnable = true;
        SrcBlend = srcalpha;
        DestBlend = invsrcalpha;
        TexCoordIndex[0] = 0;
        ColorOp[0] = modulate;
        ColorArg1[0] = texture;
        ColorArg2[0] = diffuse;
        AlphaOp[0] = modulate;
        AlphaArg1[0] = texture;
        AlphaArg2[0] = diffuse;
        ColorOp[1] = disable;
        AlphaOp[1] = disable;
    }
}

technique sprite_fx_alpha_top
{
    pass p0
    {
        ZEnable = false;
        ZWriteEnable = false;
        FogEnable = false;
        Lighting = false;
        CullMode = none;
        AlphaTestEnable = false;
        AlphaBlendEnable = true;
        SrcBlend = srcalpha;
        DestBlend = invsrcalpha;
        TexCoordIndex[0] = 0;
        ColorOp[0] = modulate;
        ColorArg1[0] = texture;
        ColorArg2[0] = diffuse;
        AlphaOp[0] = modulate;
        AlphaArg1[0] = texture;
        AlphaArg2[0] = diffuse;
        ColorOp[1] = disable;
        AlphaOp[1] = disable;
    }
}

technique sprite_fx_glow
{
    pass p0
    {
        ZEnable = true;
        ZWriteEnable = false;
        FogEnable = false;
        Lighting = false;
        CullMode = none;
        AlphaTestEnable = false;
        AlphaBlendEnable = true;
        SrcBlend = srcalpha;
        DestBlend = invsrcalpha;
        TexCoordIndex[0] = 0;
        ColorOp[0] = modulate;
        ColorArg1[0] = texture;
        ColorArg2[0] = diffuse;
        AlphaOp[0] = modulate;
        AlphaArg1[0] = texture;
        AlphaArg2[0] = diffuse;
        ColorOp[1] = disable;
        AlphaOp[1] = disable;
    }
    pass p1
    {
        ZEnable = true;
        ZWriteEnable = false;
        FogEnable = false;
        Lighting = false;
        CullMode = none;
        AlphaTestEnable = false;
        AlphaBlendEnable = true;
        SrcBlend = srcalpha;
        DestBlend = one;
        TexCoordIndex[0] = 0;
        ColorOp[0] = modulate;
        ColorArg1[0] = texture;
        ColorArg2[0] = diffuse;
        AlphaOp[0] = selectarg2;
        AlphaArg2[0] = diffuse;
        ColorOp[1] = disable;
        AlphaOp[1] = disable;
    }
}

technique sprite_fx_glow_top
{
    pass p0
    {
        ZEnable = false;
        ZWriteEnable = false;
        FogEnable = false;
        Lighting = false;
        CullMode = none;
        AlphaTestEnable = false;
        AlphaBlendEnable = true;
        SrcBlend = srcalpha;
        DestBlend = invsrcalpha;
        TexCoordIndex[0] = 0;
        ColorOp[0] = modulate;
        ColorArg1[0] = texture;
        ColorArg2[0] = diffuse;
        AlphaOp[0] = modulate;
        AlphaArg1[0] = texture;
        AlphaArg2[0] = diffuse;
        ColorOp[1] = disable;
        AlphaOp[1] = disable;
    }
    pass p1
    {
        ZEnable = false;
        ZWriteEnable = false;
        FogEnable = false;
        Lighting = false;
        CullMode = none;
        AlphaTestEnable = false;
        AlphaBlendEnable = true;
        SrcBlend = srcalpha;
        DestBlend = one;
        TexCoordIndex[0] = 0;
        ColorOp[0] = modulate;
        ColorArg1[0] = texture;
        ColorArg2[0] = diffuse;
        AlphaOp[0] = selectarg2;
        AlphaArg2[0] = diffuse;
        ColorOp[1] = disable;
        AlphaOp[1] = disable;
    }
}
