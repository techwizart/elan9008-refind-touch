
/*
 * ELAN9008 (04F3:43C7) I2C-HID -> EFI_ABSOLUTE_POINTER_PROTOCOL
 * Target: ASUS ROG Flow Z13 2025 / AMD platform firmware with
 * EFI_I2C_MASTER_PROTOCOL
 */

#ifndef EFI_FUNCTION_WRAPPER
#define EFI_FUNCTION_WRAPPER
#endif

#include <efi.h>
#include <efilib.h>

#ifndef EFI_NATIVE_INTERFACE
#define EFI_NATIVE_INTERFACE 0
#endif

#define ELAN_I2C_ADDR 0x10
#define FORCE_MASTER_INDEX 0

#define GPIO_MMIO_BASE 0xFED81500u
#define GPIO_IRQ_PIN 9
#define AMD_GPIO_PIN_STS (1u << 16)
#define AMD_GPIO_IRQ_STS (1u << 28)
#define IRQ_ACTIVE_LOW 1

#define HID_DESC_REG 0x0001
#define I2C_FLAG_READ 0x00000001

#define I2C_HID_OPCODE_RESET 0x01
#define I2C_HID_OPCODE_SET_POWER 0x08
#define I2C_HID_PWR_ON 0x00

#define MAX_REPORT_DESC 1024
#define MAX_INPUT_BUF 256
#define MAX_HID_FIELDS 192
#define TOUCH_DRAIN_MAX 24

#define FALLBACK_MAX_X 2560
#define FALLBACK_MAX_Y 1596

#define EFI_ABSP_TouchActive 0x00000001
#define MSABI __attribute__((ms_abi))

static const UINT8 gAddrCandidates[] = {ELAN_I2C_ADDR, 0x15, 0x2c,
                                        0x2a,          0x4a, 0x5d};

static EFI_GUID EfiI2cMasterProtocolGuid = {
    0xcd72881f,
    0x45b5,
    0x4feb,
    {0x98, 0xc8, 0x31, 0x3d, 0xa8, 0x11, 0x74, 0x62}};

static EFI_GUID AbsolutePointerProtocolGuid = {
    0x8d59d32b,
    0xc655,
    0x4ae9,
    {0x9b, 0x15, 0xf2, 0x59, 0x04, 0x99, 0x2a, 0x43}};

typedef struct {
  UINT32 StructureSizeInBytes;
  UINT32 MaximumReceiveBytes;
  UINT32 MaximumTransmitBytes;
  UINT32 MaximumTotalBytes;
} MY_EFI_I2C_CONTROLLER_CAPABILITIES;

typedef struct {
  UINT32 Flags;
  UINT32 LengthInBytes;
  UINT8 *Buffer;
} MY_EFI_I2C_OPERATION;

typedef struct {
  UINTN OperationCount;
  MY_EFI_I2C_OPERATION Operation[1];
} MY_EFI_I2C_REQUEST_PACKET;

typedef struct {
  UINTN OperationCount;
  MY_EFI_I2C_OPERATION Operation[2];
} MY_EFI_I2C_REQUEST_PACKET_2;

typedef struct _MY_EFI_I2C_MASTER_PROTOCOL MY_EFI_I2C_MASTER_PROTOCOL;

typedef EFI_STATUS(EFIAPI *MY_I2C_SET_BUS_FREQUENCY)(
    const MY_EFI_I2C_MASTER_PROTOCOL *This, UINTN *BusClockHertz);
typedef EFI_STATUS(EFIAPI *MY_I2C_RESET)(
    const MY_EFI_I2C_MASTER_PROTOCOL *This);
typedef EFI_STATUS(EFIAPI *MY_I2C_START_REQUEST)(
    const MY_EFI_I2C_MASTER_PROTOCOL *This, UINTN SlaveAddress,
    MY_EFI_I2C_REQUEST_PACKET *RequestPacket, EFI_EVENT Event,
    EFI_STATUS *I2cStatus);

struct _MY_EFI_I2C_MASTER_PROTOCOL {
  MY_I2C_SET_BUS_FREQUENCY SetBusFrequency;
  MY_I2C_RESET Reset;
  MY_I2C_START_REQUEST StartRequest;
  const MY_EFI_I2C_CONTROLLER_CAPABILITIES *I2cControllerCapabilities;
};

typedef struct {
  UINT64 AbsoluteMinX, AbsoluteMinY, AbsoluteMinZ;
  UINT64 AbsoluteMaxX, AbsoluteMaxY, AbsoluteMaxZ;
  UINT32 Attributes;
} MY_ABSOLUTE_POINTER_MODE;

typedef struct {
  UINT64 CurrentX, CurrentY, CurrentZ;
  UINT32 ActiveButtons;
} MY_ABSOLUTE_POINTER_STATE;

typedef struct _MY_ABSOLUTE_POINTER_PROTOCOL MY_ABSOLUTE_POINTER_PROTOCOL;

typedef EFI_STATUS(MSABI *MY_ABS_RESET)(MY_ABSOLUTE_POINTER_PROTOCOL *This,
                                        BOOLEAN ExtendedVerification);
typedef EFI_STATUS(MSABI *MY_ABS_GET_STATE)(MY_ABSOLUTE_POINTER_PROTOCOL *This,
                                            MY_ABSOLUTE_POINTER_STATE *State);

struct _MY_ABSOLUTE_POINTER_PROTOCOL {
  MY_ABS_RESET Reset;
  MY_ABS_GET_STATE GetState;
  EFI_EVENT WaitForInput;
  MY_ABSOLUTE_POINTER_MODE *Mode;
};

typedef struct {
  UINT16 wHIDDescLength;
  UINT16 bcdVersion;
  UINT16 wReportDescLength;
  UINT16 wReportDescRegister;
  UINT16 wInputRegister;
  UINT16 wMaxInputLength;
  UINT16 wOutputRegister;
  UINT16 wMaxOutputLength;
  UINT16 wCommandRegister;
  UINT16 wDataRegister;
  UINT16 wVendorID;
  UINT16 wProductID;
  UINT16 wVersionID;
  UINT16 reserved1;
  UINT16 reserved2;
} HID_DESC;

typedef struct {
  UINT8 report_id;
  UINT16 usage_page;
  UINT16 usage;
  UINT32 bit_offset;
  UINT32 bit_size;
  INT32 logical_min;
  INT32 logical_max;
} HID_FIELD;

static MY_EFI_I2C_MASTER_PROTOCOL *gI2c = NULL;
static UINTN gSlaveAddr = ELAN_I2C_ADDR;
static HID_DESC gHid;
static UINT8 gReportDesc[MAX_REPORT_DESC];
static UINT8 gInputBuf[MAX_INPUT_BUF];

static HID_FIELD gFields[MAX_HID_FIELDS];
static UINTN gFieldCount = 0;
static INTN gTipField = -1;
static INTN gXField = -1;
static INTN gYField = -1;
static UINT8 gBestReportId = 0;
static BOOLEAN gHasReportIds = FALSE;

static MY_ABSOLUTE_POINTER_MODE gAbsMode;
static MY_ABSOLUTE_POINTER_PROTOCOL gAbs;
static EFI_HANDLE gAbsHandle = NULL;

static BOOLEAN gReady = FALSE;
static BOOLEAN gInGetState = FALSE;

static UINT32 gpio_read(UINTN pin) {
  volatile UINT32 *r = (volatile UINT32 *)(UINTN)(GPIO_MMIO_BASE + pin * 4);
  return *r;
}

static void gpio_write(UINTN pin, UINT32 val) {
  volatile UINT32 *r = (volatile UINT32 *)(UINTN)(GPIO_MMIO_BASE + pin * 4);
  *r = val;
}

static BOOLEAN gpio_irq_ready(void) {
  BOOLEAN level_high =
      (gpio_read(GPIO_IRQ_PIN) & AMD_GPIO_PIN_STS) ? TRUE : FALSE;
#if IRQ_ACTIVE_LOW
  return level_high ? FALSE : TRUE;
#else
  return level_high ? TRUE : FALSE;
#endif
}

static void gpio_clear_irq(void) {
  UINT32 r = gpio_read(GPIO_IRQ_PIN);
  gpio_write(GPIO_IRQ_PIN, r | AMD_GPIO_IRQ_STS);
}

static UINT16 le16(const UINT8 *p) {
  return (UINT16)p[0] | ((UINT16)p[1] << 8);
}

static void put_le16(UINT8 *p, UINT16 v) {
  p[0] = (UINT8)(v & 0xff);
  p[1] = (UINT8)((v >> 8) & 0xff);
}

static INT32 sign_extend(UINT32 v, UINTN bytes) {
  if (bytes == 0)
    return 0;
  if (bytes == 1)
    return (INT8)v;
  if (bytes == 2)
    return (INT16)v;
  return (INT32)v;
}

static UINT32 get_bits(const UINT8 *buf, UINTN bit_offset, UINTN bit_count) {
  UINT32 v = 0;
  if (bit_count > 32)
    bit_count = 32;
  for (UINTN i = 0; i < bit_count; i++) {
    UINTN b = bit_offset + i;
    if (buf[b >> 3] & (1u << (b & 7)))
      v |= (1u << i);
  }
  return v;
}

static EFI_STATUS i2c_write(UINT8 *wbuf, UINT32 wlen) {
  MY_EFI_I2C_REQUEST_PACKET pkt;
  EFI_STATUS i2c_status = EFI_SUCCESS;

  SetMem(&pkt, sizeof(pkt), 0);
  pkt.OperationCount = 1;
  pkt.Operation[0].Flags = 0;
  pkt.Operation[0].LengthInBytes = wlen;
  pkt.Operation[0].Buffer = wbuf;

  EFI_STATUS st = uefi_call_wrapper(gI2c->StartRequest, 5, gI2c, gSlaveAddr,
                                    &pkt, NULL, &i2c_status);
  return EFI_ERROR(st) ? st : i2c_status;
}

static EFI_STATUS i2c_read_only(UINT8 *rbuf, UINT32 rlen) {
  MY_EFI_I2C_REQUEST_PACKET pkt;
  EFI_STATUS i2c_status = EFI_SUCCESS;

  SetMem(&pkt, sizeof(pkt), 0);
  pkt.OperationCount = 1;
  pkt.Operation[0].Flags = I2C_FLAG_READ;
  pkt.Operation[0].LengthInBytes = rlen;
  pkt.Operation[0].Buffer = rbuf;

  EFI_STATUS st = uefi_call_wrapper(gI2c->StartRequest, 5, gI2c, gSlaveAddr,
                                    &pkt, NULL, &i2c_status);
  return EFI_ERROR(st) ? st : i2c_status;
}

static EFI_STATUS i2c_write_read(UINT8 *wbuf, UINT32 wlen, UINT8 *rbuf,
                                 UINT32 rlen) {
  MY_EFI_I2C_REQUEST_PACKET_2 pkt;
  EFI_STATUS i2c_status = EFI_SUCCESS;

  SetMem(&pkt, sizeof(pkt), 0);
  pkt.OperationCount = 2;
  pkt.Operation[0].Flags = 0;
  pkt.Operation[0].LengthInBytes = wlen;
  pkt.Operation[0].Buffer = wbuf;
  pkt.Operation[1].Flags = I2C_FLAG_READ;
  pkt.Operation[1].LengthInBytes = rlen;
  pkt.Operation[1].Buffer = rbuf;

  EFI_STATUS st =
      uefi_call_wrapper(gI2c->StartRequest, 5, gI2c, gSlaveAddr,
                        (MY_EFI_I2C_REQUEST_PACKET *)&pkt, NULL, &i2c_status);
  return EFI_ERROR(st) ? st : i2c_status;
}

static EFI_STATUS i2c_hid_cmd_4(UINT8 opcode, UINT8 byte0) {
  UINT8 cmd[4];
  put_le16(cmd, gHid.wCommandRegister);
  cmd[2] = byte0;
  cmd[3] = opcode;
  return i2c_write(cmd, 4);
}

static EFI_STATUS i2c_hid_set_power(UINT8 power_state) {
  EFI_STATUS st =
      i2c_hid_cmd_4(I2C_HID_OPCODE_SET_POWER, (UINT8)(power_state & 0x0f));
  uefi_call_wrapper(BS->Stall, 1, 60000);
  return st;
}

static EFI_STATUS i2c_hid_reset(void) {
  EFI_STATUS st = i2c_hid_cmd_4(I2C_HID_OPCODE_RESET, 0x00);
  uefi_call_wrapper(BS->Stall, 1, 150000);
  return st;
}

static EFI_STATUS read_hid_descriptor(HID_DESC *out) {
  UINT8 reg[2];
  UINT8 d[30];

  put_le16(reg, HID_DESC_REG);
  SetMem(d, sizeof(d), 0);
  SetMem(out, sizeof(*out), 0);

  EFI_STATUS st = i2c_write_read(reg, 2, d, sizeof(d));
  if (EFI_ERROR(st))
    return st;

  out->wHIDDescLength = le16(d + 0);
  out->wReportDescLength = le16(d + 4);
  out->wReportDescRegister = le16(d + 6);
  out->wInputRegister = le16(d + 8);
  out->wMaxInputLength = le16(d + 10);
  out->wCommandRegister = le16(d + 16);
  out->wDataRegister = le16(d + 18);
  out->wVendorID = le16(d + 20);
  out->wProductID = le16(d + 22);
  out->wVersionID = le16(d + 24);

  return out->wHIDDescLength == 0x001e ? EFI_SUCCESS : EFI_DEVICE_ERROR;
}

static EFI_STATUS read_report_descriptor(void) {
  UINT8 reg[2];
  UINT16 len = gHid.wReportDescLength;

  if (len == 0)
    return EFI_UNSUPPORTED;
  if (len > MAX_REPORT_DESC)
    len = MAX_REPORT_DESC;

  put_le16(reg, gHid.wReportDescRegister);
  SetMem(gReportDesc, sizeof(gReportDesc), 0);
  return i2c_write_read(reg, 2, gReportDesc, len);
}

static void add_field(UINT8 report_id, UINT16 usage_page, UINT16 usage,
                      UINT32 bit_offset, UINT32 bit_size, INT32 logical_min,
                      INT32 logical_max) {
  if (gFieldCount >= MAX_HID_FIELDS)
    return;

  gFields[gFieldCount].report_id = report_id;
  gFields[gFieldCount].usage_page = usage_page;
  gFields[gFieldCount].usage = usage;
  gFields[gFieldCount].bit_offset = bit_offset;
  gFields[gFieldCount].bit_size = bit_size;
  gFields[gFieldCount].logical_min = logical_min;
  gFields[gFieldCount].logical_max = logical_max;
  gFieldCount++;
}

static BOOLEAN is_interesting(UINT16 page, UINT16 usage) {
  if (page == 0x0d && usage == 0x42)
    return TRUE;
  if (page == 0x0d && usage == 0x32)
    return TRUE;
  if (page == 0x0d && usage == 0x51)
    return TRUE;
  if (page == 0x01 && usage == 0x30)
    return TRUE;
  if (page == 0x01 && usage == 0x31)
    return TRUE;
  return FALSE;
}

static void parse_report_descriptor(void) {
  UINT32 bitpos[256];
  UINT16 usage_page = 0;
  INT32 logical_min = 0;
  INT32 logical_max = 0;
  UINT32 report_size = 0;
  UINT32 report_count = 0;
  UINT8 report_id = 0;
  UINT16 usages[96];
  UINTN usage_count = 0;
  UINT16 usage_min = 0;
  UINT16 usage_max = 0;
  BOOLEAN have_usage_min = FALSE;
  BOOLEAN have_usage_max = FALSE;

  SetMem(bitpos, sizeof(bitpos), 0);
  gFieldCount = 0;
  gTipField = -1;
  gXField = -1;
  gYField = -1;
  gBestReportId = 0;
  gHasReportIds = FALSE;

  UINTN len = gHid.wReportDescLength;
  if (len > MAX_REPORT_DESC)
    len = MAX_REPORT_DESC;

  for (UINTN p = 0; p < len;) {
    UINT8 b = gReportDesc[p++];

    if (b == 0xfe) {
      if (p + 1 >= len)
        break;
      UINT8 ll = gReportDesc[p++];
      p++;
      p += ll;
      continue;
    }

    UINTN size_code = b & 0x03;
    UINTN item_size = (size_code == 3) ? 4 : size_code;
    UINTN item_type = (b >> 2) & 0x03;
    UINTN item_tag = (b >> 4) & 0x0f;
    UINT32 uval = 0;

    if (p + item_size > len)
      break;

    for (UINTN i = 0; i < item_size; i++) {
      uval |= ((UINT32)gReportDesc[p + i]) << (8 * i);
    }

    INT32 sval = sign_extend(uval, item_size);
    p += item_size;

    if (item_type == 1) {
      switch (item_tag) {
      case 0x0:
        usage_page = (UINT16)uval;
        break;
      case 0x1:
        logical_min = sval;
        break;
      case 0x2:
        logical_max = sval;
        break;
      case 0x7:
        report_size = uval;
        break;
      case 0x8:
        report_id = (UINT8)uval;
        gHasReportIds = TRUE;
        break;
      case 0x9:
        report_count = uval;
        break;
      default:
        break;
      }
    } else if (item_type == 2) {
      switch (item_tag) {
      case 0x0:
        if (usage_count < 96)
          usages[usage_count++] = (UINT16)uval;
        break;
      case 0x1:
        usage_min = (UINT16)uval;
        have_usage_min = TRUE;
        break;
      case 0x2:
        usage_max = (UINT16)uval;
        have_usage_max = TRUE;
        break;
      default:
        break;
      }
    } else if (item_type == 0) {
      if (item_tag == 0x8) {
        BOOLEAN constant = (uval & 0x01) ? TRUE : FALSE;

        for (UINT32 i = 0; i < report_count; i++) {
          UINT16 usage = 0;

          if (i < usage_count) {
            usage = usages[i];
          } else if (have_usage_min && have_usage_max) {
            usage = (UINT16)(usage_min + i);
            if (usage > usage_max)
              usage = usage_max;
          } else if (usage_count > 0) {
            usage = usages[usage_count - 1];
          }

          if (!constant && is_interesting(usage_page, usage)) {
            add_field(report_id, usage_page, usage, bitpos[report_id],
                      report_size, logical_min, logical_max);
          }

          bitpos[report_id] += report_size;
        }
      }

      usage_count = 0;
      have_usage_min = FALSE;
      have_usage_max = FALSE;
    }
  }

  for (UINTN i = 0; i < gFieldCount; i++) {
    if (gFields[i].usage_page == 0x0d && gFields[i].usage == 0x42 &&
        gTipField < 0)
      gTipField = (INTN)i;
    if (gFields[i].usage_page == 0x01 && gFields[i].usage == 0x30 &&
        gXField < 0)
      gXField = (INTN)i;
    if (gFields[i].usage_page == 0x01 && gFields[i].usage == 0x31 &&
        gYField < 0)
      gYField = (INTN)i;
  }

  if (gXField >= 0) {
    gBestReportId = gFields[gXField].report_id;
  } else if (gTipField >= 0) {
    gBestReportId = gFields[gTipField].report_id;
  }

  UINT64 max_x = FALLBACK_MAX_X;
  UINT64 max_y = FALLBACK_MAX_Y;

  if (gXField >= 0 && gFields[gXField].logical_max > 0)
    max_x = (UINT64)gFields[gXField].logical_max;
  if (gYField >= 0 && gFields[gYField].logical_max > 0)
    max_y = (UINT64)gFields[gYField].logical_max;

  gAbsMode.AbsoluteMinX = 0;
  gAbsMode.AbsoluteMinY = 0;
  gAbsMode.AbsoluteMinZ = 0;
  gAbsMode.AbsoluteMaxX = max_x;
  gAbsMode.AbsoluteMaxY = max_y;
  gAbsMode.AbsoluteMaxZ = 0;
  gAbsMode.Attributes = 0;
}

static BOOLEAN parse_input_payload(UINT8 *payload, UINTN payload_len, UINT64 *x,
                                   UINT64 *y, BOOLEAN *touch) {
  if (payload_len == 0)
    return FALSE;

  UINT8 rid = gHasReportIds ? payload[0] : 0;
  if (gHasReportIds && rid != gBestReportId)
    return FALSE;

  UINTN base_bits = gHasReportIds ? 8 : 0;
  UINTN avail_bits = payload_len * 8;

  if (gXField < 0 || gYField < 0)
    return FALSE;

  HID_FIELD *xf = &gFields[gXField];
  HID_FIELD *yf = &gFields[gYField];

  if (base_bits + xf->bit_offset + xf->bit_size > avail_bits)
    return FALSE;
  if (base_bits + yf->bit_offset + yf->bit_size > avail_bits)
    return FALSE;

  *x = get_bits(payload, base_bits + xf->bit_offset, xf->bit_size);
  *y = get_bits(payload, base_bits + yf->bit_offset, yf->bit_size);

  if (gTipField >= 0) {
    HID_FIELD *tf = &gFields[gTipField];
    if (base_bits + tf->bit_offset + tf->bit_size > avail_bits) {
      *touch = TRUE;
    } else {
      *touch = get_bits(payload, base_bits + tf->bit_offset, tf->bit_size)
                   ? TRUE
                   : FALSE;
    }
  } else {
    *touch = TRUE;
  }

  return TRUE;
}

static EFI_STATUS poll_touch(UINT64 *x, UINT64 *y, BOOLEAN *active) {
  UINT16 max_len = gHid.wMaxInputLength;
  BOOLEAN got = FALSE;
  UINT64 lx = 0;
  UINT64 ly = 0;
  BOOLEAN lt = FALSE;

  if (max_len == 0 || max_len > MAX_INPUT_BUF)
    max_len = MAX_INPUT_BUF;
  if (!gpio_irq_ready())
    return EFI_NOT_READY;

  for (UINTN i = 0; i < TOUCH_DRAIN_MAX; i++) {
    if (!gpio_irq_ready())
      break;

    SetMem(gInputBuf, sizeof(gInputBuf), 0);
    EFI_STATUS st = i2c_read_only(gInputBuf, max_len);
    if (EFI_ERROR(st))
      break;

    UINT16 report_size = le16(gInputBuf);
    if (report_size == 0 || report_size == 0xffff || report_size < 2 ||
        report_size > max_len)
      continue;

    if (parse_input_payload(gInputBuf + 2, report_size - 2, &lx, &ly, &lt)) {
      *x = lx;
      *y = ly;
      *active = lt;
      got = TRUE;
    }
  }

  gpio_clear_irq();
  return got ? EFI_SUCCESS : EFI_NOT_READY;
}

static void drain_discard(void) {
  UINT16 max_len = gHid.wMaxInputLength;
  if (max_len == 0 || max_len > MAX_INPUT_BUF)
    max_len = MAX_INPUT_BUF;

  if (gpio_irq_ready()) {
    SetMem(gInputBuf, sizeof(gInputBuf), 0);
    i2c_read_only(gInputBuf, max_len);
    gpio_clear_irq();
  }
}

static void reset_handshake(void) {
  UINT16 max_len = gHid.wMaxInputLength;
  if (max_len == 0 || max_len > MAX_INPUT_BUF)
    max_len = MAX_INPUT_BUF;

  for (UINTN i = 0; i < 60; i++) {
    if (gpio_irq_ready()) {
      SetMem(gInputBuf, sizeof(gInputBuf), 0);
      i2c_read_only(gInputBuf, max_len);
      gpio_clear_irq();
      return;
    }
    uefi_call_wrapper(BS->Stall, 1, 5000);
  }
}

static EFI_STATUS MSABI elan_abs_reset(MY_ABSOLUTE_POINTER_PROTOCOL *This,
                                       BOOLEAN ExtendedVerification) {
  gInGetState = FALSE;
  return EFI_SUCCESS;
}

static EFI_STATUS MSABI elan_abs_get_state(MY_ABSOLUTE_POINTER_PROTOCOL *This,
                                           MY_ABSOLUTE_POINTER_STATE *State) {
  if (!gReady || !State)
    return EFI_INVALID_PARAMETER;
  if (gInGetState)
    return EFI_NOT_READY;

  gInGetState = TRUE;

  UINT64 x = 0;
  UINT64 y = 0;
  BOOLEAN touch = FALSE;
  EFI_STATUS st = poll_touch(&x, &y, &touch);

  if (EFI_ERROR(st)) {
    gInGetState = FALSE;
    return EFI_NOT_READY;
  }

  State->CurrentX = x;
  State->CurrentY = y;
  State->CurrentZ = 0;
  State->ActiveButtons = touch ? EFI_ABSP_TouchActive : 0;

  gInGetState = FALSE;
  return EFI_SUCCESS;
}

static VOID MSABI elan_wait_notify(EFI_EVENT Event, VOID *Context) {
  if (!gReady)
    return;
  if (gpio_irq_ready())
    uefi_call_wrapper(BS->SignalEvent, 1, Event);
}

static EFI_STATUS install_abs_protocol(void) {
  gAbs.Reset = elan_abs_reset;
  gAbs.GetState = elan_abs_get_state;
  gAbs.Mode = &gAbsMode;

  EFI_STATUS st = uefi_call_wrapper(
      BS->CreateEvent, 5, EVT_NOTIFY_WAIT, TPL_NOTIFY,
      (EFI_EVENT_NOTIFY)(VOID *)elan_wait_notify, NULL, &gAbs.WaitForInput);
  if (EFI_ERROR(st))
    return st;

  return uefi_call_wrapper(BS->InstallProtocolInterface, 4, &gAbsHandle,
                           &AbsolutePointerProtocolGuid, EFI_NATIVE_INTERFACE,
                           &gAbs);
}

static EFI_STATUS probe_addresses_on_current_master(void) {
  UINTN n = sizeof(gAddrCandidates) / sizeof(gAddrCandidates[0]);

  for (UINTN i = 0; i < n; i++) {
    HID_DESC test;

    gSlaveAddr = gAddrCandidates[i];
    SetMem(&test, sizeof(test), 0);

    EFI_STATUS st = read_hid_descriptor(&test);
    if (!EFI_ERROR(st) && test.wVendorID == 0x04f3 &&
        test.wProductID == 0x43c7) {
      gHid = test;
      return EFI_SUCCESS;
    }
  }

  return EFI_NOT_FOUND;
}

static EFI_STATUS locate_i2c_master(void) {
  EFI_HANDLE *handles = NULL;
  UINTN count = 0;

  EFI_STATUS st =
      uefi_call_wrapper(BS->LocateHandleBuffer, 5, ByProtocol,
                        &EfiI2cMasterProtocolGuid, NULL, &count, &handles);
  if (EFI_ERROR(st))
    return st;

  for (UINTN i = 0; i < count; i++) {
#if (FORCE_MASTER_INDEX >= 0)
    if (i != (UINTN)FORCE_MASTER_INDEX)
      continue;
#endif

    MY_EFI_I2C_MASTER_PROTOCOL *m = NULL;

    st = uefi_call_wrapper(BS->HandleProtocol, 3, handles[i],
                           &EfiI2cMasterProtocolGuid, (VOID **)&m);
    if (EFI_ERROR(st) || !m || !m->StartRequest)
      continue;

    gI2c = m;

    if (probe_addresses_on_current_master() == EFI_SUCCESS) {
      uefi_call_wrapper(BS->FreePool, 1, handles);
      return EFI_SUCCESS;
    }
  }

  gI2c = NULL;
  uefi_call_wrapper(BS->FreePool, 1, handles);
  return EFI_NOT_FOUND;
}

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
  EFI_STATUS st;

  InitializeLib(ImageHandle, SystemTable);

  st = locate_i2c_master();
  if (EFI_ERROR(st))
    return st;

  st = read_report_descriptor();
  if (EFI_ERROR(st))
    return st;

  parse_report_descriptor();
  if (gXField < 0 || gYField < 0)
    return EFI_UNSUPPORTED;

  gpio_clear_irq();

  st = i2c_hid_set_power(I2C_HID_PWR_ON);
  if (EFI_ERROR(st))
    return st;

  st = i2c_hid_reset();
  if (EFI_ERROR(st))
    return st;

  reset_handshake();

  st = i2c_hid_set_power(I2C_HID_PWR_ON);
  if (EFI_ERROR(st))
    return st;

  gpio_clear_irq();
  drain_discard();

  gReady = TRUE;
  st = install_abs_protocol();
  if (EFI_ERROR(st)) {
    gReady = FALSE;
    return st;
  }

  return EFI_SUCCESS;
}
