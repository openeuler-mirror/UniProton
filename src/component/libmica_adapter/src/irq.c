/* SPDX-License-Identifier: MulanPSL-2.0 */
#include <mica/platform/system/uniproton/irq.h>

/* Only Xen's event upcall reaches one vCPU; native bridges remain UP-only. */
#if defined(OS_OPTION_SMP) && !defined(OS_OPTION_XEN)
#error "libmica domain IRQ bridge is UP-only"
#endif

#ifdef LIBMICA_BAREMETAL_GICV3_SGI
#if !defined(__aarch64__) || !defined(OS_GIC_VER) || (OS_GIC_VER != 3) || defined(OS_OPTION_XEN)
#error "LIBMICA_BAREMETAL_GICV3_SGI requires native AArch64 GICv3"
#endif

#include "mica_irq_config.h"
#include "prt_gic_external.h"

/* UP only. Native HwiArg owns the context, not a parallel registration table. */
static mica_irq_handler_t bridge_fn;
static unsigned bridge_irq = ~0u;

static void dispatch(HwiArg arg)
{
    bridge_fn((void *)arg);
}

int mica_request_irq(unsigned irq, mica_irq_handler_t fn, void *arg)
{
    if (irq > MAX_SGI_ID || !fn)
        return -EINVAL;
    uintptr_t state = PRT_HwiLock();
    if (bridge_fn) {
        PRT_HwiRestore(state);
        return -EBUSY;
    }
    U32 ret = PRT_HwiDisable(irq);
    if (ret == OS_OK) {
        /* Discard stale SGIs before installing the new handler. */
        OsGicClearPendingBit(irq);
        ret = PRT_HwiSetAttr(irq, 12, OS_HWI_MODE_ENGROSS);
    }
    if (ret == OS_OK) {
        bridge_fn = fn;
        bridge_irq = irq;
        ret = PRT_HwiCreate(irq, dispatch, (HwiArg)arg);
        if (ret != OS_OK) {
            bridge_fn = NULL;
            bridge_irq = ~0u;
        }
    }
    PRT_HwiRestore(state);
    return ret == OS_OK ? 0 : -EIO;
}

int mica_trigger_irq(unsigned irq)
{
    if (irq > MAX_SGI_ID || bridge_irq != irq || !bridge_fn)
        return -EINVAL;
    OsGicTrigIntToCores(irq, MICA_GICV3_SGI_HOST_TARGETLIST);
    return 0;
}

int mica_sync_release_irq(unsigned irq, mica_deadline_t deadline)
{
    if (irq > MAX_SGI_ID)
        return -EINVAL;
    /* Reject expired requests; native Delete cannot be interrupted by this deadline. */
    if (mica_now_ns() >= deadline)
        return -ETIMEDOUT;

    /* On UP the baremetal IRQ only wakes a task; task-context release cannot
     * overlap that callback, and the local IRQ lock prevents new dispatch. */
    uintptr_t state = PRT_HwiLock();
    int result = 0;
    if (!bridge_fn || bridge_irq != irq) {
        result = -EINVAL;
    } else if (PRT_HwiDelete(irq) != OS_OK) {
        result = -EIO;
    } else {
        bridge_fn = NULL;
        bridge_irq = ~0u;
    }
    PRT_HwiRestore(state);
    return result;
}
#else
/* Domain-init serializes the single physical IRQ registration. Request does
 * not enable; native HwiArg carries the argument without a second record. */
static mica_irq_handler_t bridge_fn;

static void dispatch(HwiArg arg)
{
    bridge_fn((void *)arg);
}

int mica_request_irq(unsigned irq, mica_irq_handler_t fn, void *arg)
{
    if (!fn)
        return -EINVAL;
    if (bridge_fn)
        return -EBUSY;

    bridge_fn = fn;
    U32 ret = PRT_HwiCreate(irq, dispatch, (HwiArg)arg);

    if (ret != OS_OK)
        bridge_fn = NULL;
    return ret == OS_OK ? 0 : -EIO;
}
#endif
