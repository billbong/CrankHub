#ifndef HUB_SAVE_PD_H
#define HUB_SAVE_PD_H
#include "pd_api.h"
#include "save.h"

// Single SDK instance. The caller owns the independently approved publisher
// and supplies the same package bytes it will launch. Never derive approval
// from the index beside the package.
const SaveFiles *pd_save_files(const struct playdate_file *api);
int pd_save_identity(SaveBuild *out,const uint8_t approved[64],const char *name,
                     const uint8_t *package,size_t size);
// A missing receipt leaves verified false. Inspection never creates Saves.
SaveResult pd_save_inspect(const struct playdate_file *,const char *,const uint8_t *,
                           size_t,SaveInfo *,int *verified);
// A USB game with no receipt runs without persistence. A present but
// invalid receipt or an unavailable save directory warrants an S01 warning.
const SaveFiles *pd_save_official(const struct playdate_file *api,SaveBuild *out,
                                  const char *name,const uint8_t *package,size_t size,
                                  int *unavailable);
#endif
