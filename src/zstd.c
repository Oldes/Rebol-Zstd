//   ____  __   __        ______        __
//  / __ \/ /__/ /__ ___ /_  __/__ ____/ /
// / /_/ / / _  / -_|_-<_ / / / -_) __/ _ \
// \____/_/\_,_/\__/___(@)_/  \__/\__/_// /
//  ~~~ oldes.huhuman at gmail.com ~~~ /_/
//
// Project: Rebol/Zstd extension
// SPDX-License-Identifier: MIT
// ===========================================================================
// Entry points for the Rebol/Zstd extension module.
//
//   REB_EXT defined ... standalone zstd-x64.rebx
//   REB_EXT absent .... compiled into the host
//
// One-time setup lives in Zstd_Init(), called from the generated `_init`
// command when the module body evaluates - not from the entry points, so
// that `Options: [delay]` can postpone it until the module is imported.
//
// The entry points themselves (RX_Init, RX_Quit, RX_Abi, RX_Call of the
// library build, OS_Init_Ext_Zstd of the embedded one) are generated into
// gen-zstd.c.
//

#include "gen-zstd.h"

// Symbols of the registered handle types. Declared in the generated header
// (from the spec's `c-header:`), defined here.
REBCNT Handle_ZstdEncoder = 0;
REBCNT Handle_ZstdDecoder = 0;


// Registers the encoder/decoder handle types and the "zstd" de/compression
// method. Runs when the module body evaluates, so it happens at the same
// point in both build modes - and only on first import under `delay`.
//
// Returns plain TRUE/FALSE, NOT an RXR_* code: RXR_FALSE is 3, which is
// truthy in C. The generated handler raises an error on FALSE, so the import fails.
int Zstd_Init(void) {
	REBHSP spec;

	// Neither handle has any path-accessible field, so get_path/set_path
	// are left unset (NULL) rather than pointed at callbacks that would
	// only ever return PE_BAD_SELECT/PE_BAD_SET - same as sqlite-stmt
	// omitting set_path in sqlite.c.
	CLEARS(&spec);
	spec.size     = sizeof(void*);
	spec.flags    = HANDLE_REQUIRES_HOB_ON_FREE;
	spec.free     = ZstdEncHandle_free;
	spec.mold     = Common_mold;
	Handle_ZstdEncoder = RL_REGISTER_HANDLE_SPEC((REBYTE*)"zstd-encoder", &spec, sizeof(spec));
	if (!IS_HANDLE_REGISTERED(Handle_ZstdEncoder)) return FALSE;

	CLEARS(&spec);
	spec.size     = sizeof(void*);
	spec.flags    = HANDLE_REQUIRES_HOB_ON_FREE;
	spec.free     = ZstdDecHandle_free;
	spec.mold     = Common_mold;
	Handle_ZstdDecoder = RL_REGISTER_HANDLE_SPEC((REBYTE*)"zstd-decoder", &spec, sizeof(spec));
	if (!IS_HANDLE_REGISTERED(Handle_ZstdDecoder)) return FALSE;

	RL_REGISTER_COMPRESS_METHOD(cb_cast("zstd"), CompressZstd, DecompressZstd);

	return TRUE;
}