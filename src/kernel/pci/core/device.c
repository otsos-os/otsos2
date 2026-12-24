/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <kernel/pci/pci.h>
#include <kernel/time.h>

u16 pci_read_command(const pci_device_t *dev) {
  if (!dev) {
    return 0;
  }
  return pci_cfg_read16(dev->bus, dev->slot, dev->function, PCI_CFG_COMMAND);
}

void pci_write_command(const pci_device_t *dev, u16 command) {
  if (!dev) {
    return;
  }
  pci_cfg_write16(dev->bus, dev->slot, dev->function, PCI_CFG_COMMAND, command);
}

int
pci_get_power_state(const pci_device_t *dev)
{
	u16 control;
	u8 cap;

	if (dev == NULL || pci_read_command(dev) == 0xFFFF) {
		return (-1);
	}
	cap = pci_find_capability(dev, PCI_CAP_ID_PM);
	if (cap == 0) {
		return (PCI_POWER_D0);
	}
	if (cap > 0xF8) {
		return (-1);
	}
	control = pci_cfg_read16(dev->bus, dev->slot, dev->function,
	    cap + PCI_PM_CTRL);
	if (control == 0xFFFF) {
		return (-1);
	}
	return (control & PCI_PM_CTRL_STATE_MASK);
}

void pci_enable_io_space(const pci_device_t *dev) {
  u16 command = pci_read_command(dev);
  command |= PCI_COMMAND_IO;
  pci_write_command(dev, command);
}

void pci_enable_memory_space(const pci_device_t *dev) {
  u16 command = pci_read_command(dev);
  command |= PCI_COMMAND_MEMORY;
  pci_write_command(dev, command);
}

void pci_enable_bus_mastering(const pci_device_t *dev) {
  u16 command = pci_read_command(dev);
  command |= PCI_COMMAND_BUS_MASTER;
  pci_write_command(dev, command);
}

/* Stop new DMA and drain outstanding PCIe reads before releasing backing.
 * The caller must first exclude submissions and device callbacks. A failed
 * fence does not transfer ownership of any DMA buffer back to software.
 */
int
pci_dma_quiesce(const pci_device_t *dev)
{
	struct bintime start, now;
	u32 attempt;
	u16 command, status;
	u8 cap;

	if (dev == NULL) {
		return (-1);
	}
	command = pci_read_command(dev);
	pci_write_command(dev, command & ~PCI_COMMAND_BUS_MASTER);
	if ((pci_read_command(dev) & PCI_COMMAND_BUS_MASTER) != 0) {
		return (-1);
	}
	cap = pci_find_capability(dev, PCI_CAP_ID_EXPRESS);
	if (cap == 0) {
		__atomic_thread_fence(__ATOMIC_SEQ_CST);
		return (0);
	}
	if (cap > 0xf4) {
		return (-1);
	}
	binuptime(&start);
	for (attempt = 0; attempt < 10000000; attempt++) {
		status = pci_cfg_read16(dev->bus, dev->slot, dev->function,
		    cap + PCI_EXP_DEVICE_STATUS);
		if ((status & PCI_EXP_TRANSACTION_PENDING) == 0) {
			__atomic_thread_fence(__ATOMIC_SEQ_CST);
			return (0);
		}
		binuptime(&now);
		bintime_sub(&now, &start);
		if (now.sec >= 1) {
			break;
		}
		__asm__ volatile("pause" ::: "memory");
	}
	return (-1);
}
