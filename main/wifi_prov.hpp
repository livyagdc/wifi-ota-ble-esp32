#pragma once

#ifdef __cplusplus
extern "C" {
#endif

bool wifi_is_provisioned(void);
bool wifi_is_connected(void);
void wifi_prov_init(void);

#ifdef __cplusplus
}
#endif
