#include <stdint.h>

#include "acpi.h"

typedef union {
    uint64_t raw;
    struct {
        uint64_t type:8;
        uint64_t length:8;
        uint64_t:16;
        uint64_t enumeration_id:8;
        uint64_t start_bus_num:8;
        uint64_t path_dev:8;
        uint64_t path_func:8;
    };
} vtd_dss_t;

typedef struct {
    uint64_t raw;
    struct {
        uint64_t type:16;
        uint64_t length:16;
        uint64_t atc_required:1;
        uint64_t:15;
        uint64_t segment_number:16;
    };
} vtd_satc_t;

typedef union {
    uint8_t raw;
    struct {
        uint8_t include_pci_all:1;
        uint8_t:7;
    };
} vtd_drhd_flags_t;

typedef struct {
    uint16_t type;
    uint16_t length;
    vtd_drhd_flags_t flags;
    uint8_t:8;
    uint16_t segment_number;

    paddr_t base;

    vtd_dss_t dss_arr[];
} vtd_drhd_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t min:4;
        uint32_t max:4;
        uint32_t:24;
    };
} vtd_ver_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t nd:3;
        uint64_t:1;
        uint64_t rwbf:1;
        uint64_t plmr:1;
        uint64_t phmr:1;
        uint64_t cm:1;
        uint64_t sagaw:5;
        uint64_t:3;
        uint64_t mgaw:6;
        uint64_t zlr:1;
        uint64_t dep:1;
        uint64_t fro:10;
        uint64_t sslps:4;
        uint64_t:1;
        uint64_t psi:1;
        uint64_t nfr:8;
        uint64_t mamv:6;
        uint64_t dwd:1;
        uint64_t drd:1;
        uint64_t fs1gp:1;
        uint64_t:2;
        uint64_t pi:1;
        uint64_t fs5lp:1;
        uint64_t ecmds:1;
        uint64_t esirtps:1;
        uint64_t esrtps:1;
    };
} vtd_cap_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t c:1;
        uint64_t qi:1;
        uint64_t dt:1;
        uint64_t ir:1;
        uint64_t eim:1;
        uint64_t dep0:1;
        uint64_t pt:1;
        uint64_t sc:1;
        uint64_t iro:10;
        uint64_t:2;
        uint64_t mhmv:4;
        uint64_t dep1:1;
        uint64_t mts:1;
        uint64_t nest:1;
        uint64_t:1;
        uint64_t dep2:1;
        uint64_t prs:1;
        uint64_t ers:1;
        uint64_t srs:1;
        uint64_t:1;
        uint64_t nwfs:1;
        uint64_t eafs:1;
        uint64_t pss:5;
        uint64_t pasid:1;
        uint64_t dit:1;
        uint64_t pds:1;
        uint64_t smts:1;
        uint64_t vcs:1;
        uint64_t ssads:1;
        uint64_t ssts:1;
        uint64_t fsts:1;
        uint64_t smpwcs:1;
        uint64_t rps:1;
        uint64_t:1;
        uint64_t pms:1;
        uint64_t adms:1;
        uint64_t rprivs:1;
        uint64_t:4;
        uint64_t sms:1;
        uint64_t:5;
    };
} vtd_ecap_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t:23;
        uint32_t cfi:1;
        uint32_t sirtp:1;
        uint32_t ire:1;
        uint32_t qie:1;
        uint32_t wbf:1;
        uint32_t:2;
        uint32_t srtp:1;
        uint32_t te:1;
    };
} vtd_gcmd_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t:23;
        uint32_t cfis:1;
        uint32_t irtps:1;
        uint32_t ires:1;
        uint32_t qies:1;
        uint32_t wbfs:1;
        uint32_t:2;
        uint32_t rtps:1;
        uint32_t tes:1;
    };
} vtd_gsts_reg_t;

typedef union {
    paddr_t raw;
    struct {
        uint64_t:10;
        uint64_t ttm:2;
        uint64_t rta:52;
    };
} vtd_rtaddr_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t did:16;
        uint64_t sid:16;
        uint64_t fm:2;
        uint64_t:25;
        uint64_t caig:2;
        uint64_t cirg:2;
        uint64_t icc:1;
    };
} vtd_ccmd_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t:32;
        uint64_t did:16;
        uint64_t dw:1;
        uint64_t dr:1;
        uint64_t:7;
        uint64_t iaig:2;
        uint64_t:1;
        uint64_t iirg:2;
        uint64_t:1;
        uint64_t ivt:1;
    };
} vtd_iotlb_inv_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t am:6;
        uint64_t:5;
        uint64_t addr:52;
        uint64_t:1;
    };
} vtd_iva_reg_t;

typedef struct {
    vtd_iotlb_inv_reg_t invalidate;
    vtd_iva_reg_t address;
} vtd_iotlb_regs_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t pfo:1;
        uint32_t ppf:1;
        uint32_t:2;
        uint32_t iqe:1;
        uint32_t ice:1;
        uint32_t ite:1;
        uint32_t dep:1;
        uint32_t fri:8;
        uint32_t:16;
    };
} vtd_fsts_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t:30;
        uint32_t ip:1;
        uint32_t im:1;
    };
} vtd_fectl_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t imd:16;
        uint32_t:16;
    };
} vtd_fedata_reg_t;

typedef union {
    uint64_t raw[2];
    struct {
        uint64_t fi:52;
        uint64_t:12;
        uint64_t sid:16;
        uint64_t:12;
        uint64_t t2:1;
        uint64_t priv:1;
        uint64_t exe:1;
        uint64_t pp:1;
        uint64_t fr:8;
        uint64_t pv:20;
        uint64_t at:2;
        uint64_t t1:1;
        uint64_t f:1;
    };
} vtd_fault_record_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t prs:1;
        uint32_t:30;
        uint32_t epm:1;
    };
} vtd_pmen_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t plmb:32;
    };
} vtd_plmbase_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t plml:32;
    };
} vtd_plmlimit_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t phmb:64;
    };
} vtd_phmbase_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t phml:64;
    };
} vtd_phmlimit_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t:4;
        uint64_t qh:15;
        uint64_t:45;
    };
} vtd_iqh_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t:4;
        uint64_t qt:15;
        uint64_t:45;
    };
} vtd_iqt_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t qs:3;
        uint64_t:8;
        uint64_t dw:1;
        uint64_t iqa:52;
    };
} vtd_iqa_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t iwc:1;
        uint32_t:31;
    };
} vtd_ics_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint32_t iqei:4;
        uint32_t:28;
        uint32_t itesid:16;
        uint32_t icesid:16;
    };
} vtd_iqercd_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t size:4;
        uint64_t:7;
        uint64_t eime:1;
        uint64_t irta:52;
    };
} vtd_irta_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t:5;
        uint64_t pqh:14;
        uint64_t:45;
    };
} vtd_pqh_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t:5;
        uint64_t pqt:14;
        uint64_t:45;
    };
} vtd_pqt_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t pqs:3;
        uint64_t:9;
        uint64_t pqa:52;
    };
} vtd_pqa_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t ppr:1;
        uint32_t pro:1;
        uint32_t:30;
    };
} vtd_prs_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t vcnt:8;
        uint64_t:2;
        uint64_t wc:1;
        uint64_t:53;
    };
} vtd_mtrrcap_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t type:8;
        uint64_t:2;
        uint64_t fe:1;
        uint64_t e:1;
        uint64_t:52;
    };
} vtd_mtrrdef_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t r0:8;
        uint64_t r1:8;
        uint64_t r2:8;
        uint64_t r3:8;
        uint64_t r4:8;
        uint64_t r5:8;
        uint64_t r6:8;
        uint64_t r7:8;
    };
} vtd_mtrr_fixed_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t type:8;
        uint64_t:4;
        uint64_t physbase:40;
        uint64_t:12;
    };
} vtd_mtrr_base_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t:11;
        uint64_t v:1;
        uint64_t physmask:40;
        uint64_t:12;
    };
} vtd_mtrr_mask_reg_t;

typedef struct {
    vtd_mtrr_base_reg_t base;
    vtd_mtrr_mask_reg_t mask;
} vtd_mtrr_var_range_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t ncntr:16;
        uint64_t cw:7;
        uint64_t:1;
        uint64_t egcnt:5;
        uint64_t:3;
        uint64_t ridfs:1;
        uint64_t didfs:1;
        uint64_t pasidfs:1;
        uint64_t atfs:1;
        uint64_t ptlfs:1;
        uint64_t:11;
        uint64_t cwe:1;
        uint64_t gfs:1;
        uint64_t ios:1;
        uint64_t pccs:1;
        uint64_t cs:3;
        uint64_t:5;
        uint64_t:4;
    };
} vtd_pmcap_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t offset:32;
    };
} vtd_pm_offset_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t pis:1;
        uint32_t:31;
    };
} vtd_pmintrsts_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t:30;
        uint32_t ip:1;
        uint32_t im:1;
    };
} vtd_pmintrctl_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t imd:16;
        uint32_t:16;
    };
} vtd_pmintrdata_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t:2;
        uint32_t ma:30;
    };
} vtd_pmintraddr_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t mua:32;
    };
} vtd_pmintruaddr_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t fs:64;
    };
} vtd_pmfrzsts_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t os:64;
    };
} vtd_pmovfsts_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t es:28;
        uint64_t:36;
    };
} vtd_pmevntcap_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t en:1;
        uint64_t io:1;
        uint64_t gfo:1;
        uint64_t:5;
        uint64_t egi:4;
        uint64_t:20;
        uint64_t es:28;
        uint64_t:4;
    };
} vtd_pmcntrcfg_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t rid:16;
        uint32_t:15;
        uint32_t en:1;
    };
} vtd_pmridflt_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t did:16;
        uint32_t:15;
        uint32_t en:1;
    };
} vtd_pmdidflt_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t pasid:20;
        uint32_t pfm:3;
        uint32_t:8;
        uint32_t en:1;
    };
} vtd_pmpasidflt_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t at:3;
        uint32_t:28;
        uint32_t en:1;
    };
} vtd_pmatflt_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t ptl:16;
        uint32_t:15;
        uint32_t en:1;
    };
} vtd_pmptlflt_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t pcc:1;
        uint32_t:7;
        uint32_t cw:8;
        uint32_t ios:1;
        uint32_t gfs:1;
        uint32_t:10;
        uint32_t egcnt:4;
    };
} vtd_pmcntrcap_reg_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t es:28;
        uint32_t egi:4;
    };
} vtd_pmcntr_evcap_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t counter:64;
    };
} vtd_pmcntr_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t cmd:8;
        uint64_t:8;
        uint64_t oa:48;
    };
} vtd_ecmd_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t ob:64;
    };
} vtd_ecmd_eo_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t ip:1;
        uint64_t sc:7;
        uint64_t:8;
        uint64_t rslt:48;
    };
} vtd_ecmd_rsp_reg_t;

typedef union {
    uint64_t raw[2];
    struct {
        uint64_t:64;
        uint64_t:64;
    };
} vtd_ecmd_sts_reg_t;

typedef union {
    uint64_t raw[8];
    struct {
        uint64_t:64;
        uint64_t:64;
        uint64_t:64;
        uint64_t:48;
        uint64_t ecnts:1;
        uint64_t dcnts:1;
        uint64_t rcfgs:1;
        uint64_t rcnts:1;
        uint64_t fcnts:1;
        uint64_t ufcnts:1;
        uint64_t:10;
        uint64_t:64;
        uint64_t:64;
        uint64_t:64;
        uint64_t:64;
    };
} vtd_ecmd_cap_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t cmd:8;
        uint64_t:8;
        uint64_t oa:48;
    };
} vtd_vcmd_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t ob:64;
    };
} vtd_vcmd_eo_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t ip:1;
        uint64_t sc:7;
        uint64_t:8;
        uint64_t rslt:48;
    };
} vtd_vcmd_rsp_reg_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t ns:1;
        uint64_t pas:1;
        uint64_t fps:1;
        uint64_t:61;
    };
} vtd_vcmd_cap_reg_t;

typedef struct {
    vtd_ver_reg_t ver;

    pad_bytes(4);

    vtd_cap_reg_t cap;
    vtd_ecap_reg_t ecap;
    vtd_gcmd_reg_t gcmd;
    vtd_gsts_reg_t gsts;
    vtd_rtaddr_reg_t rtaddr;
    vtd_ccmd_reg_t ccmd;

    pad_bytes(4);

    vtd_fsts_reg_t fsts;
    vtd_fectl_reg_t fectl;
    vtd_fedata_reg_t fedata;
    paddr_t fea;

    pad_bytes(28);

    vtd_pmen_reg_t pmen;
    vtd_plmbase_reg_t plmbase;
    vtd_plmlimit_reg_t plmlimit;
    vtd_phmbase_reg_t phmbase;
    vtd_phmlimit_reg_t phmlimit;
    vtd_iqh_reg_t iqh;
    vtd_iqt_reg_t iqt;
    vtd_iqa_reg_t iqa;

    pad_bytes(4);

    vtd_ics_reg_t ics;
    vtd_fectl_reg_t iecctl;
    vtd_fedata_reg_t iecdata;
    paddr_t iecaddr;
    vtd_iqercd_reg_t iqercd;
    vtd_irta_reg_t irta;
    vtd_pqh_reg_t pqh;
    vtd_pqt_reg_t pqt;
    vtd_pqa_reg_t pqa;

    pad_bytes(4);

    vtd_prs_reg_t prs;
    vtd_fectl_reg_t prqctl;
    vtd_fedata_reg_t prqdata;
    paddr_t prqaddr;

    pad_bytes(16);

    vtd_mtrrcap_reg_t mtrrcap;
    vtd_mtrrdef_reg_t mtrrdef;

    pad_bytes(16);

    vtd_mtrr_fixed_reg_t mtrr_fixed[11];

    pad_bytes(8);

    vtd_mtrr_var_range_t mtrr_var[10];

    pad_bytes(224);

    vtd_pmcap_reg_t pmcap;

    pad_bytes(8);

    vtd_pm_offset_reg_t pm_config_offset;
    vtd_pm_offset_reg_t pm_freeze_offset;
    vtd_pm_offset_reg_t pm_overflow_offset;
    vtd_pm_offset_reg_t pm_counter_offset;

    pad_bytes(4);

    vtd_pmintrsts_reg_t pmintrsts;
    vtd_pmintrctl_reg_t pmintrctl;
    vtd_pmintrdata_reg_t pmintrdata;
    vtd_pmintraddr_reg_t pmintraddr;
    vtd_pmintruaddr_reg_t pmintruaddr;

    pad_bytes(72);

    vtd_pmevntcap_reg_t pmevntcap[16];
    vtd_ecmd_reg_t ecmd;
    vtd_ecmd_eo_reg_t ecmd_eo;
    vtd_ecmd_rsp_reg_t ecmd_rsp;

    pad_bytes(8);

    vtd_ecmd_sts_reg_t ecmd_sts;
    vtd_ecmd_cap_reg_t ecmd_cap;

    pad_bytes(2448);

    vtd_vcmd_reg_t vcmd;
    vtd_vcmd_eo_reg_t vcmd_eo;
    vtd_vcmd_rsp_reg_t vcmd_rsp;

    pad_bytes(24);

    vtd_vcmd_cap_reg_t vcmd_cap;

    pad_bytes(456);
} vtd_regs_t;

int vtd_initialise(acpi_dmar_t* dmar);
