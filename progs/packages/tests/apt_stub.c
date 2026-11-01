/* !DEFINES!

$define %func pm_update_run as function with args config
$define %func pm_apply_plan as function with args config, catalogue, plan

*/

/* !SPACE!

$space %export pm_update_run, pm_apply_plan

*/

/* Host query tests do not open the network transport. */
#include <pm_update.h>
#include <pm_apply.h>

int
pm_update_run(const struct pm_config *config)
{
	(void)config;
	return (PKG_EUNSUPPORTED);
}

int
pm_apply_plan(const struct pm_config *config,
    const struct pm_catalogue *catalogue, const struct pm_plan *plan)
{
	(void)config;
	(void)catalogue;
	(void)plan;
	return (PKG_EUNSUPPORTED);
}
