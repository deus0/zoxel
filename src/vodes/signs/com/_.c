// its board, in blocks before its turn: its face's middle from its voxel's (its words' depth, front +z), its size; the
//  block's, its words' colour the block's FontFillColor
zoxc_float3(SignBoardPosition);
zoxc_float2(SignBoardSize);
zox_tag(SignTextLink);      // a sign's block vox -> its words' text, on a canvas3 of its own over its board
// a character rewording a sign (sign_use, maybe on a worker): sign_use_system opens its window on the main thread
zoxc_int3(SignUseBlock);
zox_tag(SignUse);
// the window of the sign a player rewords (its SignUseBlock)
zox_tag(SignWindow);
zox_tag(SignFocused);       // its field focused once, to type in at once
zox_tag(SignFieldLink);     // its input field
zox_tag(SignWindowLink);    // a player's open one

void zox_components_signs(ecs* world) {
    zoxd_float3(SignBoardPosition);
    zoxd_float2(SignBoardSize);
    zoxd_nf_link(SignTextLink);
    zoxd_int3(SignUseBlock);
    zoxd_tag(SignUse);
    zoxd_tag(SignWindow);
    zoxd_nf_tag(SignFocused);
    zoxd_nf_link(SignFieldLink);
    zoxd_nf_link(SignWindowLink);
}
