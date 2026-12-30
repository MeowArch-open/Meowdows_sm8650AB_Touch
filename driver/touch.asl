        Device (ZTCH)
        {
            Name (_HID, "ZRN0042")
            Name (_UID, One)
            Name (_CCA, One)
            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x0F130000, 0x4000)
                Memory32Fixed (ReadWrite, 0x0F1A1000, 0x2000)
            })
        }
