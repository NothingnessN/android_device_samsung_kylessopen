# GT-S7560 CM13 doğrulama ve batarya teşhisi

Bu kayıt eski bring-up bölümlerinin güncel durum ekidir. ROM/kernel derlenmedi;
bölüm yazma, şifreleme ve reboot yapılmadı. Fiziksel testler ertelendi.
Ham log, medya ve kişisel tanımlayıcılar depoya alınmadı.

## Cihaz ve doğrulama kapsamı

13 Aralık tarihli `6.0.1 MOI10E` build ve
`3.0.101-KarmaKernel-gab38cdf-dirty` çalışıyor; tüm güncel kaynakları içeren
yeni build değil. RIL, BT vendor, kamera shim, Camera2 APK ve dalvik önbelleği
geçici bind mount ile değişmiş. `kylink` yok. Kaynaktaki framework BT otomatik
açılış değişikliği kurulu sayılmaz.

| Alan | Etiket ve sonuç |
| --- | --- |
| vold | **DOĞRULANDI**: kurulu dosyanın SHA-256'sı beş alan düzeltmesinden sonra derlenen çıktı ile aynı. Yalnızca dahil oluş doğrulandı; şifreleme çalıştırılmadı. |
| RIL | **GEÇİCİ DOĞRULANDI**: v6 kaydı, baseband, yalnız IMEI uzunluğu 15. SIM ilk loglarda takılı değildi, çalışırken takıldı. ABSENT'in regresyon olduğu gösterilemedi. |
| Operatör/EDGE/arama/SMS | **TEST EDİLEMEDİ**: SIM takılı normal açılış, sonra kayıt/veri ve fiziksel arama/SMS gerekiyor. |
| Fotoğraf | **GEÇİCİ DOĞRULANDI**: gerçek Camera2 APK'da API1 ile arka 2560×1920, ön 640×480 JPEG çözüldü. Eski APK CaptureModule yolunda bozuk JPEG ile çöküyordu. |
| Video/galeri | **GEÇİCİ DOĞRULANDI**: MP4 ve galeri açılışı var; uzun kayıt, senkron ve kayıt sonrası launcher'a dönüş sorunu kapatılmadı. |
| Bluetooth | **GEÇİCİ DOĞRULANDI**: BCSP/HCI başlangıcı ve elle BLE_ON→ON; tarama isteği kabul edildi. Gerçek hedef keşfi başarısız. Eşleştirme **TEST EDİLEMEDİ**; kapat/aç ve CPU döngüsü açık. |
| Hoparlör | **DOĞRULANDI**: kullanıcı tekrar oynatılan medya tonunu duydu. İlk zil seviyesi sıfırdı; zil, kablolu kulaklık ve BT yönlendirmesi **TEST EDİLEMEDİ**. |
| microSD | **DOĞRULANDI**: vold/FUSE altında bağlı; yazma/çıkarıp takma dayanıklılığı sınanmadı. |
| Browser | **GEÇİCİ DOĞRULANDI**: gerçek HTTPS sayfasının metni uiautomator ile okundu. Kaynaktaki yazılımsal çizimin yeni build testi ayrıca gerekli. |
| Wi-Fi | **DOĞRULANDI**: mevcut modüllerle HTTPS 200 ve son kısa koşuda 60/60 ping, kayıp yok; ortalama 50,848 ms, maksimum 260,114 ms. Uzun kararlılık kanıtı değil. Modüller değiştirilmedi. |
| PIN | **TEST EDİLEMEDİ**: yalnız normal ekran kilidi seçicisi açıldı. Kullanıcının belirleyeceği PIN ile kilitle/aç gerekli. Şifreleme menüsü açılmadı. |

## Video: süre ve zaman damgaları ayrı

| Örnek | Son video PTS+süre | Son ses PTS+süre | En büyük video PTS−DTS |
| --- | ---: | ---: | ---: |
| Yaklaşık 58 sn | 58,022189 sn | 58,165986 sn | 0,528400 sn |
| Uzun, eski profil | 143,196944 sn | 149,095329 sn | 1,486022 sn |

İlk örnekte önceki 0,675 sn akış süresi farkı tek başına işitsel senkron
ölçümü değil; paket bitiş farkı yaklaşık 0,144 sn. Uzun örnekte 5,898 sn
bitiş farkı ayrıca açık.
`frameworks/av/media/libstagefright/codecs/m4v_h263/enc/SoftMPEG4Encoder.cpp:436,491,515`
giriş zamanını çıkışa taşır, sıfır bayt çıktı da üretebilir.
`MediaCodecSource.cpp:589` her giriş zamanını DTS kuyruğuna ekler. Boş çıktılar
ACodec tarafından tekrar kullanılıp üst katmana ulaşmayınca eski DTS birikir.
0009 yaması yalnız bu cihazın yazılımsal MPEG-4 encoder'ında DTS=PTS kullanır.
**SADECE KAYNAKTA**; cihaz testi yapılmadı.

Son kontrollü logda launcher'a otomatik dönüşün nedeni kanıtlanmadı; BT
ayarlarının açılması kamera onPause olayını tetiklemiş. Yeni build'de Kamera
simgesinden 10 sn/2 dk kayıt, stop sonrası resumed activity ve crash logu
ayrı alınmalı. Bu sorun senkron yamasıyla kapatılmış sayılmaz.

## Akıcılık ve BT CPU döngüsü

İlk launcher koşusunda 120 geçerli kare: ortanca 85,67 ms, p90 98,71 ms;
%95,8'i 16,67 ms üzerinde. Hedeflenen akıcılık sağlanmıyor.
BT HeadsetStateMac iş parçacığı tek CPU'nun yaklaşık %90'ını tüketiyordu.
Native stack Looper hata günlüğünde; strace sürekli
`epoll_pwait(...,16,-1,NULL,8) = EINVAL` gösterdi. Epoll tanıtıcısının başka
iş parçacıklarında kapanıp eventfd olarak yeniden kullanılması yakalandı.
Asıl nesne/kapama yolu kesinleşmedi; körlemesine Looper veya kernel yaması yok.
Süreç yenileme ve kapat/aç sonrası sağlıklı BT koşusunda BT CPU %0,
toplam boşta yaklaşık %3–4 görüldü. Sonraki başlangıçta hata yeniden üretildi;
izleme zamanlaması da sonucu etkiliyor. Kalıcı BT düzeltmesi iddia edilmiyor.

CPU döngüsü yokken Ayarlar'ın 120 kare örneği: ortanca 60,53 ms, p90 89,16 ms.
Ortanca RenderThread kuyruğu 16,59 ms, çizim 10,02 ms, swap 14,40 ms.
Grafik darboğazı bağımsız sürüyor. Performance governor ve preserve kapatma
önceki denemelerde belirgin kazanç sağlamadı, geri alındı. Draw-defer A/B/A
ortancaları 56,81 / 65,64 / 73,23 ms; fayda kanıtı yok, kalıcı ayar eklenmedi.
Atrace tracing seçenekleri mevcut kernelde yok. EGL/gralloc/SF beklemelerini
ayıran ölçüm gerekiyor; HWC/fence sözleşmesi ve korunan OC/dokunmatik değişmedi.

Logd SIGSEGV ayrı: 0008 kesik parantezli tag/ kısa girdilerde sınır dışı
erişimi engeller. Gerçek parser, korunan sayfa/ASan/UBSan testinde eski kodla
çöküyor; yama ile sınır örnekleri ve 200.000 üretilmiş satır geçiyor.
**SADECE KAYNAKTA**. Geçici `logd.klogd=false` mevcut; dmesg hâlâ okunuyor.

## Batarya veri yolu: kaynak kanıtları

Yollar `/srv/android/cm13/kernel/samsung/kylessopen` köküne göre.

| İşlev | Dosya:satır | Bulgu |
| --- | --- | --- |
| Model seçimi | `arch/arm/mach-msm/board-kyle.c:808` | Koşulsuz D2_ACTIVE, yani 4,35 V dalı. vf_adc model seçmiyor. |
| I2C/RCOMP | `arch/arm/mach-msm/board-kyle.c:815,825,838,846` | aries_charger.psy_fuelgauge bağlantısı, GPIO I2C bus 6, adres 0x36, CONFIG=0x501c. |
| Voltaj | `drivers/power/fuelgauge_max17048.c:313` | Üst 12 bit ×1250 µV. |
| SOC | `drivers/power/fuelgauge_max17048.c:331` | D2_ACTIVE ham yüzde yüzdelik biriminde floor(word×0,1953125), yaklaşık word/512×100. Sonuç floor((raw−110)×100/(9900−110)), 0–100 sınırı. |
| Full-SOC | `include/linux/fuelgauge_max17048.h:43`; `drivers/power/fuelgauge_max17048.c:472` | Kyle FULL_SOC_DEFAULT=9900; D2_ACTIVE ayarlanabilir full_soc yerine sabit değeri seçiyor. |
| Sıcaklık | `drivers/power/fuelgauge_max17048.c:681` | RCOMP 20°C'de 80; sıcak tarafta −0,3/°C, soğukta −6,075/°C, tamsayı bölme; alt CONFIG baytı 0x1c. 23°C'de yuvarlama nedeniyle 80 kalabilir, 24°C'de 79. |
| Android yüzdesi | `drivers/power/msm_battery.c:1694,2289,2893` | Fuel gauge kaynak; modem SOC dalı seçilmiyor. Full flag 100, bazı koşullarda 100→99 ve 0→1. Büyük yükselmeyi süzen filtre yok. |
| Periyot | `drivers/power/fuelgauge_max17048.c:45,492,956`; `drivers/power/msm_battery.c:284` | FG 30 sn deferrable work; msm_battery 20 sn. Sysfs capacity okuması SOC'yi de yeniler. |
| Uyku/uyanma | `drivers/power/fuelgauge_max17048.c:989`; `drivers/power/msm_battery.c:3552` | FG işi iptal, resume'da hemen work; quick-start yok. msm_battery suspend alarmı <5% ise 1 dk, aksi halde 10 dk; resume work+20 sn timer. |
| Reset yolları | `drivers/power/fuelgauge_max17048.c:265,606,839`; `drivers/power/msm_battery.c:1310` | MODE=0x4000 quick-start ve 500 ms bekleme; sysfs/özel property yolu. Yazılmadı. |
| I2C hata kusuru | `drivers/power/fuelgauge_max17048.c:182` | i2c_transfer başarısı ==2 diye denetlenmiyor; hata/kısa aktarımda doldurulmamış tampon yine SOC/voltaj olabilir. Olay anında oluştuğu kanıtlanmadı. |
| vf_adc | `drivers/power/msm_battery.c:2799` | Proc-comm ADC, varlık/şarj kontrolü; şarj bağlıyken eşik 500. 11/29/35 eşik altında; tek başına model kanıtı değil. |
| Akım | `drivers/power/msm_battery.c:2942` | batt_fuel_current yalnız BQ27425 dalında doldurulur. MAX17048'de 0 ölçüm değil; chg_current_adc modem şarj alanıdır, net akım sayılmaz. |
| USB | `drivers/misc/fsaxxxx_usbsw.c:427,576,591` | FSA attach/detach callback'leri şarj/USB durumunu etkiler; kablo çekilmeden hayalet şarj hipotezi sınanamaz. |

### Sysfs ve healthd

Sınıflar `ac,battery,usb`; ac/usb alanları `online,type,uevent`.
Battery okunabilen alanları: batt_fuel_current, batt_full_check, batt_slate_mode,
batt_temp, batt_temp_adc, batt_temp_aver, batt_temp_check, batt_temp_degc,
batt_type, batt_vf, batt_vf_adc, batt_vol, batt_vol_adc, batt_vol_aver, capacity,
charging_source, chargingblock_clear, chg_current_adc, chg_temp_event_check,
fg_read_soc, health, off_backlight, present, status, talk_gsm, talk_wcdma,
technology, temp, type, uevent, voltage_max_design, voltage_min_design,
voltage_now, vt_call. auth_battery/batt_reset_soc/fg_reset_soc okuması boş;
yazılmadı. current_now ve wireless sınıfı yok.
Status Charging, health Good, present 1, technology Li-ion. İlk temp=230
(23°C), sonraki USB koşusu=310. Design voltaj 4300/2800 yayınlanması µV
standardıyla uyumsuz görünür; voltage_now yaklaşık 4,3 milyon µV.

`system/core/healthd/BatteryMonitor.cpp:659,667,682` yolları keşfeder;
`:209` capacity okur, voltajı /1000 ile mV yapar. `healthd.cpp:250` power_supply
uevent'inde günceller. `:287` CLOCK_BOOTTIME_ALARM timerfd ister; kernel
`fs/timerfd.c:262` yalnız CLOCK_MONOTONIC/REALTIME kabul eder. CONFIG_TIMERFD=y
yeterli değil; wakealarm_init hatası bu eksikle açıklanır, SOC hesabı değildir.
Kaynak varsayılanı QCOM_HARDWARE altında fast=600 sn, slow=−1; diğer dalda
60/600 sn. Kurulu healthd hash'i yerel çıktıdan farklı, kurulu periyot kesin
değil. Başarısız timerfd yüzünden periodic alarm kurulamaz; kernel uevent ve
ayrı Android alarm yolu ayrıca mevcut.

### Register yorumu ve hipotezler

Veri sayfası: https://www.analog.com/media/en/technical-documentation/data-sheets/MAX17048-MAX17049.pdf

VCELL 78,125 µV/bit; sürücü düşük dört biti atıp 1250 µV çarpıyor, çözünürlük
azalır. CONFIG üst bayt RCOMP, alt bayt kontrol/uyarı. CRATE işaretli değer
×0,208 %/saat; akım değil. SOC veri sayfasında word/256. Örnek 0xb7c2 ile
%183,76 çıkar; sürücünün /512 dalı ham %91,87, ayarlı %92 verir. Özel model
ölçeklemesi bilinmeden /256'ya geçmek doğru değil, %100'e kenetleyebilir.
MODEL TABLE çözülmedi. STATUS=0x01ff içindeki 0x0100 reset indicator ile
uyumlu; başlangıçtan beri set kalması yeni reset zamanını göstermez.
Ayrılmış bitler yorumlanmadı.

| Hipotez | Durum |
| --- | --- |
| RCOMP/model | Olası: sabit model/ölçek farkı var, yük/dinlenme kanıtı yok. |
| Ölçekleme/düzeltme | Yol doğrulandı, kalibrasyon yanlışlığı kanıtlanmadı. Full/99 kuralı 99↔100'ü açıklar; %15→60'ı açıklamaz. I2C hata kusuru ayrı aday. |
| Resume/I2C/reset | Resume quick-start yapmaz. Olay anına bağlanan I2C hata/reset yok; düşük yüzde sıçraması yakalanmadı. |
| FSA/kaçak şarj | TEST EDİLEMEDİ: USB takılı; fiziksel kaçak/uyku akımı bu düğümlerden ölçülemez. |
| Gerçek tüketim | Kanıtlı katkı: BT CPU döngüsü, bluesleep/msm_serial_hs_dma uyanık tutma kayıtları. Korunan OC/dokunmatik katkısının miktarı ölçülmedi. |

Son USB koşusu 187 sn, 7 örnek: %99→100, 4,303750–4,343750 V, 31°C,
ekran açık, usb_online=1, current_now=NA. %15→%40–60 olayı yok; deşarj/uyku
akımı hesaplanamaz. Betik wakelock almadan çalıştı. Son kontrol ROM'da awk
olmadığını gösterdi: önceki koşuda CSV/tam dmesg var, artımlı events dosyası
boştu. Ayrıştırıcı ek bağımlılık gerektirmeyen shell koduna dönüştürüldü;
önceki ham dmesg korunuyor. Son betik cihazda sınandı: iki örnek arası 30 sn,
iki olay grubu, toplam 524 eşsiz olay satırı; ikinci gruptaki kernel zamanları
ilk gruptan yeni. Wakelock alınmadı; USB takılı olduğundan deşarj testi değil.

### Kernel önerileri — uygulanmadı; kullanıcı kararı gerekli

1. `fuelgauge_max17048.c:182`: ret==2 denetimi, hatayı get_soc/get_vcell'e
   taşıma ve son geçerli değer/hata sayacı. Risk: uzun arızada bayat yüzde;
   yaş/hata görünür olmalı. Somut kod kusuru, olayın kök nedeni henüz değil.
2. USB'siz sıçrama/model belgesi sonrasında `board-kyle.c:808,843` model/RCOMP
   değerlendirmesi. Şimdi /512→/256 veya tahmini RCOMP değişikliği önerilmiyor.
3. Timerfd alarm-clock desteği ayrı kernel uyumluluk çalışması; yalnız config
   değişikliği yetmez, yüzde kalibrasyonu gibi sunulmamalı.

Dokunmatik no-sleep, 1360 MHz, Melfas/early-suspend değişmedi. Üç korunan
kaynak hash'i PORTING_NOTES ile aynı. Derleme kernelindeki önceden mevcut
board/ath6kl/SELinux değişikliklerine dokunulmadı.

## Kayıtlar, geri alma, sonraki fiziksel koşu

Host özel kayıtları `/tmp/opencode/s7560-followup-20261217` altında.
Cihaz araçları/kayıtları `/data/local/tmp/kyvalidation-20261217` ve
`/data/local/tmp/batlog-usb-followup-20261217` altında. Süreç yenileme ve
draw-defer denemesi mevcut rollback'e kaydedildi. Draw-defer ilk değere döndü,
governor ondemand, render_dirty_regions true. Geri alma:
`sh /data/local/tmp/kyvalidation-20261217/rollback.sh`.
Önceki Camera2 denemelerinde üst üste mount var; eski rollback tüm katmanları
kaldırmayı garanti etmiyor. Geçici mount'lar normal reboot'ta kaybolur;
kullanıcı hazır olmadan reboot yapılmadı. İlk takipte PC BT ayarı değişmedi;
aşağıdaki devamda geçici keşif görünürlüğü açılıp geri getirildi.

USB'siz koşu şimdi başlatılmadı. Araç `device/samsung/kylessopen/tools/batlog.sh`
ürüne kurulmaz. Sleep wakelock almaz; awake kontrolü en çok 30 dk tutar.
30 sn aralığa toplama süresi dahil; suspend boşluğu beklenen davranıştır.

1. Betiği `/data/local/tmp/batlog.sh` yoluna gönder. Yeni çıktı diziniyle
   `nohup setsid sh /data/local/tmp/batlog.sh sleep <dizin> 14400` başlat;
   PID ve ilk CSV satırını doğrula, çıktıları özel dosyaya yönlendir.
2. USB'yi çıkar; normal kullanımda %15–20'ye yaklaş, şarj bağlama.
3. Kilitle, 30 dk bekle; açıp yüzdeyi gözle, 1 dk bekle, USB'yi bağla.
4. `<dizin>/STOP` oluştur; süreç bitince dizini çek. usb_online=0 bölümü analiz edilir.
5. Benzer seviyede ayrı `awake` 1800 sn koşusu; USB çıkar, ekran kapalı 20 dk
   bekle, sonra bağlayıp çek. Bu bilinçli uyanık kontroldür, normal uyku değil.

## /system bütçesi ve yeni build kontrolü

Yeni blob/modül/APK eklenmedi. Tanı araçları ve raporlar /system'e kurulmaz:
ek kurulu dosya yükü **0 bayt**. 0008 mevcut logd'yi, 0009 libstagefright'ı
değiştirir. Derleme olmadığı için binary boyut farkı **ölçülemedi**, 0 kabul
edilmemeli. Son image sınırı 1.153.433.600 bayt; ext4 blok/boş blok ölçmeden
sığdı denmez. Aşarsa optional uygulamaların ölçülmüş boyutlarına bakılmalı;
aktif sürücü/modül çıkarılmamalı.

Yeni build: vold provenance; mountsuz RIL+SIM; iki JPEG, kısa/uzun MP4 ve stop;
BT otomatik ON, gerçek keşif/eşleştirme, üç kapat/aç ve boşta CPU/Looper;
logd kernel okuyucu açık test; aynı launcher/Ayarlar kare ölçümü; Wi-Fi/microSD;
duyulabilir zil/kulaklık; normal PIN kilitle/aç; USB'siz batarya.
Şifreleme test edilmez. Aşama 3 kararlılık kullanıcıya sorulmadan başlatılmaz.

## Aynı gün devam: kaynak düzeltmesi ve karşı testler

Kanıtlar artık kalıcı `~/ky-evidence/` altında: önceki iki dizinin kopyaları ve
`session-20261217`. Ham dosyalar, adresler, modem tanımlayıcıları ve binary'ler
depoya alınmadı. Bu devamda da ROM/kernel derlenmedi, reboot/flash yapılmadı.

| Alan | Etiket ve ek sonuç |
| --- | --- |
| BT HCI/keşif | **GEÇİCİ DOĞRULANDI**: HCI başlatma ve inquiry complete status=0; görünür PC ile denemede inquiry result yok. PC de telefonu keşfetmedi. Gerçek keşif/eşleştirme sorunu açık. |
| BT fd/CPU | **TEST EDİLEMEDİ**: 35 sn ptrace koşusunda eventpoll kapama yakalanmadı; 256 close giriş/çıkış kaydı var. Aynı koşuda eski EINVAL döngüsü yok; sonraki boşta BT CPU %0, toplam user/system %1+%1. Kök neden kesinleşmedi. |
| btmac | **SADECE KAYNAKTA**: başarısız NV okumasında çıktı üretmeme, sıfır/multicast adres reddi, fd=0 kabulü, erken çıkışta close ve kısa yazma kontrolü. Yeni build dizinindeki aynı dosyaya eşitlendi; kurulu btmac ve kayıtlı adres değiştirilmedi. |
| RIL provenance | **GEÇİCİ DOĞRULANDI**: çalışan libcm/QCRIL SHA-256 çifti önceki geçici çiftle aynı; iki vendor ağacındaki KitKat çiftinden farklı. Yeni build'in aynı davranışı vereceği gösterilmedi; bloblar değiştirilmedi. |
| Grafik A/B/A | **GEÇİCİ DOĞRULANDI**: aynı Ayarlar hareketleri, her koşu 120 kare. render_dirty_regions true/false/true ortanca 73,09/67,72/68,84 ms; p90 95,25/93,91/93,38 ms. False için tekrarlanabilir fayda yok; true geri yüklendi. |
| Batarya I2C önerisi | **SADECE KAYNAKTA**: uygulanmamış 0009 kernel önerisi hazır; hata enjeksiyonlu çıkarılmış işlev testleri geçti. Yüzde sıçramasının nedeni veya cihazda çözümü kanıtlanmadı. |
| Kamera/Browser açılışı | **GEÇİCİ DOĞRULANDI**: Kamera intent'i CameraActivity'yi resumed yaptı; Browser HTTPS sayfasındaki Example Domain metni UI ağacında okundu. Yeni çekim, kayıt sonrası davranış veya görsel kalite kanıtı değil. |

btmac testi gerçek kaynak dosyasını host ASan/UBSan altında derleyip NV hata,
sıfır/multicast veri, ters byte sırası, fd=0 ve mevcut dosyayı koruma yollarını
sınadı. ARM GCC 4.9/Android-21 tek dosya derlemesi `-Wall -Wextra -Werror` ile
geçti; ARM derlemesi gerçek system/core başlıklarıyla da geçti.
Link/ROM/boot testi değil. Mevcut adres dosyası boş değilse korunur;
yama eski bozuk adresi kendiliğinden düzeltmez. Denetleyicinin bildirdiği adresin
uygunsuz olması ayrıca açık; bu yardımcıdan geldiği kanıtlanmadı.

İkinci 35 sn ptrace koşusu kapat/aç sırasında 130 close giriş/çıkış kaydı ve
altı epoll kapanışı yakaladı. Beşi `Looper::~Looper` → `RefBase::decStrong`
yoluna çözüldü; kurulu libutils ile yerel sembollerin Build ID'si eşleşti.
Bu normal kapanışlarla eski canlı Looper fd'sinin kaybı aynı olay olarak
gösterilemedi. Altıncı kapanış BT native stack'indeydi; rastgele stack word'lerini
tam unwind kabul etmek doğru değil. BT sonradan state=12/ON'a geri doğrulandı.

BT denemesi eşleşmiş cihaz eklemedi. PC başlangıç durumu powered=yes,
discoverable=no, pairable=yes, discovering=no olarak geri doğrulandı. Telefonda
tarama iptal edildi, başlangıçtaki ON korundu. HCI için yeni kalıcı snoop ayarı
açılmadı; dumpsys içindeki bellek özeti çözüldü. UART/bluesleep BT açıkken etkin
kaldı; eski OFF anlık görüntüsü kapanış geçişine rastladığından uyku farkını
kanıtlamıyor.

İki videoda video paket aralığı ortancası yaklaşık 33 ms, maksimum yaklaşık
66 ms; 200 ms üzeri boşluk yok. Eski klibin 5,898 sn ses/video bitiş farkının
kayıt başlangıcı, HAL zamanı veya stop kuyruğundan hangisine ait olduğu bu
veriyle belirlenemedi. 0009 sistem yaması DTS birikimi için ayrı kalır; süre
farkını çözmüş sayılmaz. Fiziksel ses/görüntü senkronu ve yeni build testi gerekli.

Yerel `kylessopen-s7560/device/device/...` kopyası gerçek KitKat HWC çalışma
referansı değil: erken CM13 bring-up dosyaları içeriyor ve display-legacy yok.
Buradan KitKat akıcılığına ilişkin sonuç çıkarılmadı. Mevcut PMEM/gralloc ve
HWC/fence yoluna kanıtsız değişiklik yapılmadı.

Ardından [gerçek CM11 referansı](https://github.com/KylessPAC/android_device_samsung_kylessopen/tree/666fc991859d2e119d021d88fd8454b8f4e82fcd)
salt okunur alındı. BoardConfig'te legacy display ve TARGET_NO_HW_VSYNC=true,
system.prop'ta üç framebuffer var; güncel ağaçtaki bu seçimlerle aynı.
Bu karşılaştırma tek başına HWC/GLES çalışma maliyetini veya KitKat FPS'ini ölçmez.
Son cihaz SurfaceFlinger dökümü Adreno 200 GLES2, 60 Hz yapılandırma, üç
480×800 framebuffer ve HWC modülü olmadığını gösteriyor. 60 Hz yapılandırma
ölçülmüş uygulama FPS'i değildir; düşük kare süreleri iddiası için kullanılamaz.

Referans `prebuilt/system/etc/init.bt.sh` önce `bccmd ... psload -r` ile
CSR yapılandırmasını yüklüyor, ardından 3 Mbaud/flow-control BCSP attach yapıyor.
PS dosyası RF yamaları, 19,2 MHz analog saat, uyku ve UART host-wake anahtarları
içeriyor. Güncel `libbt-vendor/bt_hardware.c` ise 115200 BCSP kuruyor; PS yükleme
yolu yok. `BT_VND_OP_FW_CFG` yalnız bridge hazır olmasına bakarak success dönüyor.
Ayrıca `bt_vendor_local_bdaddr` yalnız saklanıyor; denetleyiciye uygulayan kod yok.
**SADECE KAYNAKTA** doğrulanan bu eksikler, HCI hazır görünürken RF keşfinin
çalışmaması ve UART/bluesleep kilitleri için adaydır; kesin kök neden değildir.
btmac dosya düzeltmesi bu iki eksikliği çözmez.

Sonraki BT çalışması CSR BCCMD kanalında cevap/status denetimli, zaman sınırlı
RAM yapılandırmasını, reset/yeniden BCSP bağlantısını ve doğrulanmış cihaz
adresini kapsamalı. Referansın sabit adresi kopyalanmamalı; flash PS store/NV
yazılmamalı. Baud ve flow-control geçişi iki uçta birlikte tasarlanmalı; RF
başarısı karşı cihazla, uyku davranışı USB'siz ölçülmeden kalıcı çözüm denmemeli.
Bu devamda PS/RF anahtarı yazılmadı, yeni firmware/config dosyası kurulmadı.

Kernel önerisinin kapsamı, probe başarısızlığı, bayat değer ve alert wakelock
riskleri [KERNEL_PATCHES.md](KERNEL_PATCHES.md) içinde. Kernel kaynağına uygulama
ayrı kullanıcı kararı gerektirir; dokunmatik/OC/Kconfig/defconfig korunmuştur.
Yeni tanı dosyaları cihaz defterine, özellik geri yükleme rollback.sh'ye eklendi.
Önceki bind mount'lar ve logd.klogd=false hâlâ geçici; katmanlı kamera mount
uyarısı geçerlidir. Yeni kalıcı /system dosyası eklenmedi, boyut farkı ölçülmedi.

### Tamamlanan 30 dk Wi-Fi koşusu

**DOĞRULANDI — mevcut kurulu modüllerle sınırlı koşu:** wlan0'a bağlanan
ping/HTTPS testi 1815,3 sn sürdü. 73 turda 730 ping gönderildi, 723 yanıt alındı;
7 kayıp, **%0,959**. 73 HTTPS isteğinin tamamı HTTP 200 verdi; host zaman aşımı
yok, 146 komutun tamamı exit=0. En büyük ping gecikmesi 984,204 ms; tur
ortalamalarının basit ortalaması 45,246 ms (tek tek paketlerin ağırlıklı
ortalaması değildir). Kayıpsız veya gecikmesiz Wi-Fi iddiası yok.

Test USB bağlıyken ve BT/UI denemeleriyle eşzamanlı yürüdü; izole RF veya
USB'siz uyku testi değildir. Yeni kernel/modül kurulmadı. Son kernel halkasında
ath6kl hata/crash/assert, BUG/Oops/panic veya disconnect eşleşmesi görülmedi.
`WMI_PSTREAM_TIMEOUT_EVENTID` kayıtları var; tek başına firmware çökmesi değildir.
Ancak dmesg halkası döndü: son döküm yalnız son yaklaşık 729,5 sn'yi içeriyor;
koşunun tamamına ait kesintisiz kernel logu yok. Ağ komutları tüm koşuda
tamamlandı; erken kernel olaylarının yokluğu bu iki dökümle kanıtlanamaz.

Son ek BT kapatma denemesi enabled=false fakat state=15/BLE_ON'da kaldı ve
UART/bluesleep etkin görünüyordu. Bu tam donanım OFF ölçümü değildir; OFF/ON
batarya tüketim farkı çıkarılmadı. Ardından BT state=12/ON geri doğrulandı.

## Hardware Composer feasibility review (English)

This section was added after the device observations above. Labels follow the
status vocabulary used in `HWC_DESIGN.md`.

- **TEMPORARILY VERIFIED:** the installed SurfaceFlinger dump had Adreno 200
  GLES2, 60 Hz configuration, three 480×800 framebuffer buffers and no HWC
  module. Existing 120-frame launcher/Settings samples are slow, but they do
  not identify HWC absence as the cause.
- **VERIFIED (source):** the CM11 reference device configuration at
  `KylessPAC/android_device_samsung_kylessopen@666fc991859d2e119d021d88fd8454b8f4e82fcd`
  requests `copybit.msm7x27a`, `gralloc.msm7x27a`, and
  `hwcomposer.msm7x27a`; it sets `TARGET_QCOM_DISPLAY_VARIANT := legacy`,
  `TARGET_NO_HW_VSYNC := true`, and `ro.config.low_ram=true`. Current CM13
  SurfaceFlinger accepts HWC API 1.0–1.5; API 1.0's `set()` replaces
  `eglSwapBuffers()`, while API 1.1+ adds framebuffer-target/fence handling,
  and API 1.3 adds virtual displays.
- **VERIFIED (kernel source):** KarmaKernel selects MDP303, PMEM, and genlock;
  ION and MDP4 are not selected. `MSMFB_BLIT` is dispatched to `msmfb_blit()`;
  MDP DMA2 uses `MDP_DMA_P_DONE`, but its killable wait result is ignored and
  panel/busy paths can skip a transfer. These interfaces establish available
  source paths, not safe HWC retirement.
- **SOURCE-ONLY interim status:** no HWC HAL or property switch is added in
  this revision. A framebuffer-only HWC would retain GLES composition and has
  no measured benefit. A CAF copybit/overlay implementation needs additional
  format, synchronization, and DMA ownership proof. Since MDP3.03 and
  `MSMFB_BLIT` exist, the evidence does not establish option C (that HWC cannot
  help); the requested A/B/C choice remains open. See [`HWC_DESIGN.md`](HWC_DESIGN.md).
- **NOT TESTED:** MDP copybit/overlay latency and correctness on the panel,
  HWC power/blank handling, HWC on/off A/B/A frame statistics, and tearing or
  camera/video regressions. Since this build contains no HWC, there is no
  enable/disable command or HWC-in-use SurfaceFlinger evidence to report.

The existing `/system` partition limit remains **1,153,433,600 bytes**. No new
HWC module/binary was added. The expanded ext4 image, available blocks, and the
combined installed size after the pending platform changes remain **NOT
TESTED** until the owner builds an image; see `BUILD_RUNBOOK.md` section 5.

## HWC source follow-up (CPU-only fallback)

The interim “no HWC source” status above is superseded by the current handoff
changes. The installed-build observations remain historical and unchanged.

- **VERIFIED (kernel source):** a valid next MDP PPP operation normally waits
  for `MDP_PPP_DONE` from the preceding operation. However,
  `mdp_ppp_pipe_wait()` retries timeout/interruption indefinitely, while the
  PPP kickoff's killable wait ignores its return and disables the PPP IRQ. The
  drain ioctl cannot return a recoverable interruption result to HWC. Failed
  drain requests may also be rejected before reaching the prior-operation
  wait. The source evidence is listed with file/line references in
  `HWC_DESIGN.md`.
- **SOURCE-ONLY:** MDP copybit is therefore disabled in the HWC. The current
  minimal HWC 1.0 uses genlock-protected CPU row copies for one exact full-screen
  opaque RGB layer, defaults off, and otherwise leaves composition to GLES.
- **VERIFIED (compile):** the HWC source passes an ARM GCC 4.9 syntax-only
  compile with `-Wall -Wextra -Werror` using CM13 `system/core`,
  `hardware/libhardware`, EGL, and the device/kernel headers.
- **VERIFIED (build):** the HWC-only module linked in the Ubuntu 14.04
  `cm13build:14.04` container. The resulting ARM ELF32 module and install and
  rollback ZIPs are in `/tmp/opencode/kylessopen-hwc-artifacts/`. Both ZIPs
  pass `unzip -t`; their updater scripts start with
  `ui_print("NothingnessN");`. No binary or raw build log was added to Git.
- **SHA-256:** module
  `8e98816ecca6bc9151a10e72192bf2fb61b68e72c9b9fc277ad95a9216be786e`;
  install ZIP
  `53af51ebf7b8e4e23867f99dae78a05503df97208a0eaf28bb9385552604820b`;
  rollback ZIP
  `d8bbe5e922948c705abf62d413f99afc0511d76a029df0f87c24291151f1b439`.
  The checksum file is `SHA256SUMS` in that scratch directory.
- **VERIFIED (recovery parse failure and package fix):** the installed HWC ZIP
  failed before making changes because its updater script called unsupported
  `set_perm` (`unknown function "set_perm"`, updater exit 6). This recovery
  registers `set_metadata`; the regenerated install ZIP uses it to set root
  ownership, mode `0644`, and the system-file SELinux label. The regenerated
  install/rollback ZIP hashes are
  `609ec44ebc5ba91927516edf045c2ec51d1bda48e5344f219801dbe7ca46b40d` and
  `d616381225c7c348792b745daf74987349a4c5490b9e4917f6fcd4ff7aa8ecb7`.
  They pass ZIP integrity checks; handset installation has not been retried.
- **NOT TESTED:** handset runtime, CPU-copy timing, the A/B/A launcher/Settings
  comparison, blank/wake, and visual regressions. No kernel source was changed
  and no full ROM/kernel baseline build was started.

## Installed HWC and USB debugging runtime investigation

- **VERIFIED (installed HWC):** `/system/lib/hw/hwcomposer.msm7x27a.so` is
  present on the running kylessopen ROM, owned by `root:root`, mode `0644`, and
  labeled `u:object_r:system_file:s0`. Pulling it over ADB produced SHA-256
  `8e98816ecca6bc9151a10e72192bf2fb61b68e72c9b9fc277ad95a9216be786e`, matching
  the built module. This confirms the standalone ZIP supplied the module; its
  absence from the ROM's `installed-files.txt` is expected because it was not
  included in the product package list.
- **VERIFIED (loaded):** boot log `/home/nothingnessn/log.txt` records
  `GT-S7560 CPU HWC 1.0 opened; MDP disabled; debug.kyle.hwc defaults off`,
  followed by `SurfaceFlinger: Using composer version 1.0`. Live
  `dumpsys SurfaceFlinger` reports HWC present/enabled and version `01000000`.
  There were no missing HWC dependencies in the module's ELF dynamic section.
- **VERIFIED (no successful CPU copies):** the initial property was empty
  (therefore the HWC defaulted off). After setting it to `1`, SurfaceFlinger
  reported `requested=on active=on`, `eligible=45`, `cpu_copies=0`,
  `lost_frames=45`, and `breaker_trips=0`; logcat repeatedly reported
  `lost frame: CPU HWC render target validation failed`. The property was
  returned to `0`. Thus the module loaded, and at least some layers passed
  eligibility, but the CPU-copy path never completed. The generic error does
  not identify which render-target check failed (buffer handle, stride,
  dimensions, format, or source/target alias); it needs a diagnostic build.
  In this validation branch the source increments `lost_frames` and returns
  without `eglSwapBuffers()` or breaker accounting, so continuing A/B/A with
  this module could drop more frames.
- **VERIFIED (launcher layer snapshot):** the captured SurfaceFlinger table
  showed a cropped 1080x960 RGBx wallpaper, a full-screen RGBA launcher layer
  with premultiplied blending, and a 480x36 status bar. None satisfies the
  experiment's exact full-screen, opaque, matching-buffer requirements in that
  snapshot. The layer table does not explain all 45 eligible attempts, which
  occurred across later display activity.
- **NOT TESTED (A/B/A):** repeated HWC-on frames were already being dropped by
  the render-target failure path. The 120-frame A/B/A run was stopped before
  testing Settings or claiming performance numbers. No CPU-copy duration exists
  (`cpu_copies=0`), so there is no valid GLES-versus-CPU-copy comparison. The
  archived earlier framestats are not a matched A/B/A set and one sample has
  only 114 frames.
- **VERIFIED (USB service absent):** live `service list` has no `usb` Binder
  service and `pm list features` has no USB host/accessory feature, while
  `/sys/class/android_usb` exists and `ro.adb.secure=1`,
  `persist.sys.usb.config=adb`, `sys.usb.config=adb`, and `adb_enabled=1`.
  `/data/misc/adb/adb_keys` contains one authorized key; `/adb_keys` is absent.
  The existing ADB host is therefore already trusted, so no RSA prompt is
  expected for that host.
- **TEMPORARILY VERIFIED (source diagnosis):** `SystemServer` starts
  `UsbService` only when USB host or accessory is declared
  (`frameworks/base/services/java/com/android/server/SystemServer.java`). The
  USB gadget sysfs directory exists, but neither feature is declared in the
  running ROM. Without `UsbService`, the `UsbDebuggingManager` which listens for
  adbd key requests is not running, so an unknown key cannot launch the RSA
  activity. The likely clear-authorizations crash follows the same omission:
  `DevelopmentSettings` dereferences `IUsbManager` without a null check and
  catches only `RemoteException`; the Binder service is absent. The captured
  `/home/nothingnessn/log.txt` contains no Settings fatal exception or USB
  debugging transaction, so the exact crash stack and an unknown-host prompt
  failure were not reproduced.
- **SOURCE-ONLY (recommended fix):** start `UsbService` for a configured USB
  gadget (`/sys/class/android_usb`) even when USB host/accessory features are
  absent, and add a null guard in Settings' clear-keys callback. A framework
  source change and new ROM build are needed for the service-start fix; a
  Settings-only APK replacement would not restore RSA prompts. Preserve the
  current authorized `adb_keys` entry. Do not tap “Revoke USB debugging
  authorizations” unless deliberately capturing the crash; re-adding a trusted
  key currently requires recovery access.

## 2026-12-17 performance follow-up: game and animation scale

All captures below are device-side observations from the installed
`6.0.1 MOI10E` test build, not a newly built ROM. Raw captures are kept outside
Git under `/home/nothingnessn/ky-evidence/`. No reboot, flash, partition write,
kernel edit, app disable, or game-scene change was made. The temporary
`stay_on_while_plugged_in=2` used to keep the display awake during A/B/A was
restored to its original `0` value.

| Item | Before → after / observation | Label | Evidence |
| --- | --- | --- | --- |
| Protected kernel sources | Touch, CPU clock-table and Kconfig hashes match `PORTING_NOTES.md` → unchanged and still matching | **DOĞRULANDI** | terminal SHA-256 capture; `PORTING_NOTES.md` |
| Asphalt CPU load | Game GL thread ~67–71% → ~82–83% in the later sample; other threads stayed small | **DOĞRULANDI** | `top-game-initial.txt`, `top-game-followup.txt` |
| Asphalt presentation cadence | 127 SurfaceView present timestamps over 5.7 s; interval median 50 ms, range 33.3–66.7 ms (~20 FPS median) | **GEÇİCİ DOĞRULANDI** | `asphalt-surfaceview-latency.txt` |
| Game RAM / swap | At the captured game snapshot: MemFree 14.9 MiB, Cached 281 MiB, swap used 1.8 MiB / 128 MiB; later idle `dumpsys meminfo` reported normal status and 325 MiB Free RAM | **GEÇİCİ DOĞRULANDI** | `game-system-state.txt`, `meminfo-game.txt`, later live `dumpsys meminfo` |
| Game crashes / BT spin | No ANR, fatal exception, game crash, or prior `HeadsetStateMac`/`epoll_pwait EINVAL` signature in the captured logcat. This is a bounded capture, not proof the issues cannot recur | **GEÇİCİ DOĞRULANDI** | `logcat-game.txt`, `top-game-initial.txt` |
| zcache kernel warnings | 23 `WARNING:` entries clustered around kernel uptime 78–79 min, including `zbud_data`, `zcache_pampd_create`, eviction/free paths; no OOM/panic was found in this capture. UP `spin_is_locked()` reports false when `CONFIG_DEBUG_SPINLOCK` is off, so `ASSERT_SPINLOCK` warnings here do not by themselves prove an unlocked/corrupt lock. No kernel action taken | **GEÇİCİ DOĞRULANDI** | `dmesg-game.txt`; `drivers/staging/zcache/{zcache-main.c,tmem.h}`, `include/linux/spinlock_up.h` |
| HWC | `debug.kyle.hwc=0`; 45 eligible attempts, 0 CPU copies, 45 lost frames in the cumulative counter. Left disabled/default-off; the CPU-copy experiment remains rejected | **DOĞRULANDI** | `surfaceflinger-game.txt`, later SurfaceFlinger snapshot, `HWC_DESIGN.md` |
| Animation scale | `am start -W` A/B/A and its paired gfxinfo summaries were **invalid for judging animation smoothness** and are withdrawn; 0.5× remains the user's preference | **TEST EDİLMEDİ** | `animation-ababa-cycles.txt` (invalid test, retained as audit trail) |
| Animation settings now | Window, transition and animator duration scales are 0.5; test-only stay-awake value restored to 0. No reboot required | **DOĞRULANDI** | live `settings get global` |

### Source-only tuning assessment

- No low-risk memory, scheduler, or renderer runtime knob was validated as a
  repeatable UI improvement. CPU governor remains `ondemand`; HWC remains off.
  The 0.5× animation choice is retained for preference only.
- The FrankenKernel commit
  `d0e853abec2d7be79f5d9b319273a0b66046b125` is titled “Dont go below 245Mhz”
  but changes the latency flag for the **122880 kHz CPU** table entry in
  `acpuclock-7201.c`; it is not a GPU overclock patch. The current MSM7x27A
  platform table in `arch/arm/mach-msm/devices-msm7x27a.c` has GPU levels
  245.76, 200 and 100 MHz, with 245.76 MHz as the maximum. A requested 250 MHz
  is already above that table; 300 MHz is about 22% above it. No matching board
  voltage/thermal qualification or safe userspace-only GPU setting was
  established. **Do not apply or build a GPU OC** without explicit approval and
  a board-specific validation plan.
- Before any optional package is disabled, its observed memory/service cost is
  to be reviewed with the user. Current game-time PSS observations: Email 6.1
  MiB, Exchange 3.6 MiB, Theme service/provider 7.3 MiB combined, Live Lock
  Screen 2.9 MiB, Weather service 2.9 MiB, AudioFX 4.6 MiB. Email, theme,
  weather and AudioFX services were present; none was disabled. Their aggregate
  savings and feature side effects have not been tested, so these are a cost
  inventory, not recommendations to disable. Core phone, messaging, SystemUI,
  Settings, camera, RIL, Bluetooth and Wi-Fi remain untouched.

### Current results and next gate

| Item | Before → after | Label | Evidence |
| --- | --- | --- | --- |
| UI tuning | 1.0× → 0.5× chosen by preference; no measured launch-time win | **GEÇİCİ DOĞRULANDI** | `animation-ababa-cycles.txt` |
| GPU OC proposal | stock table max 245.76 MHz → no change; 250–300 MHz remains unapproved/unvalidated | **SADECE KAYNAKTA** | `devices-msm7x27a.c`, FrankenKernel commit patch |
| Optional app actions | no packages disabled → no change pending user review | **TEST EDİLMEDİ** | `meminfo-game.txt`, `activity-services-game.txt` |

Next performance work should capture repeatable launcher/QS and app-transition
framestats under a fixed interaction script and compare the same scene before
and after one reversible change. Do not infer smoothness from the game's
subjective first lap or from `am start -W` alone.

## 2026-12-17 performance follow-up: corrected 1380 MHz baseline

The user changed the active server source ceiling to 1380 MHz. The installed
handset independently reports `scaling_max_freq=1380000`; all measurements in
this section use that runtime ceiling. The changes in
`/home/nothingnessn/kylessopen-cm13/device/samsung/kylessopen/cm.mk`,
`libaudio/HardwarePinSwitching.c`, and the product overlay predated this work
and were left untouched. Raw device captures remain outside Git in
`/home/nothingnessn/ky-evidence/`.

### Corrected earlier animation claim

`am start -W` reports activity start/resume timing; it does not measure frame
pacing. Withdraw the earlier “0.5x has no launch-time gain” conclusion and the
paired, unstructured gfxinfo comparison. No 0.5x performance conclusion is
made. The user's chosen 0.5x window, transition, and animator scales remain
active. No animation setting was packaged as a performance fix.

### Launcher and Quick Settings baseline with black wallpaper

The earlier report recorded a wallpaper-present 120-frame run at median 85.67
ms and p90 98.71 ms. The retained `runtime3-framestats.txt` file separately
parses to 114 valid rows at p50/p90/p99 95.42/108.86/128.52 ms, so those are
not the same capture. Both precede the 1380 MHz ceiling and use different
interaction runs. The new black-wallpaper run has 120 valid Trebuchet
frame-stat records at 1380 MHz: median 84.21 ms, p90 95.04 ms, p99 106.26 ms.
Summary counters for the run were 564 rendered, 560 janky, 424
missed-vsync, 308 slow-UI-thread, 8 slow-bitmap-upload and 541 slow-draw-command
frames. The small numeric difference is not an apples-to-apples wallpaper
effect; the user's visual observation was no visible change. Do not repeat the
wallpaper experiment and leave the black wallpaper choice to the user.

Quick Settings was confirmed open by a UI hierarchy containing
`com.android.systemui:id/quick_settings_container` and the notification panel.
SystemUI `dumpsys gfxinfo` returned **0 frames** and SurfaceFlinger returned no
StatusBar layer latency samples, despite the visible panel. Trebuchet supplied
the 120 valid frames above. Treat SystemUI frame pacing as unavailable from
these capture interfaces, not as zero-cost rendering.

| Item | Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- | --- |
| Wallpaper-present vs black-wallpaper launcher | Prior report 85.67/98.71 ms p50/p90 → 84.21/95.04/106.26 ms p50/p90/p99; raw prior file separately parses 95.42/108.86/128.52 ms. Runs differ in CPU ceiling and interaction; no attributable gain | **GEÇİCİ DOĞRULANDI** | prior validation § “Akıcılık”; `runtime3-framestats.txt`; `qs-black-launcher-gfxinfo-1380.txt` | Wallpaper is user-controlled; no change by agent |
| QS/SystemUI gfxinfo | No valid SystemUI frame sample → 0 gfxinfo frames; QS hierarchy confirms panel opened | **TEST EDİLMEDİ** | `qs-black-systemui-gfxinfo-1380.txt`; `qs-open-ui-1380.xml` | None |
| Launcher black-wallpaper run | 120 valid frames; p50/p90/p99 84.21/95.04/106.26 ms | **GEÇİCİ DOĞRULANDI** | `qs-black-launcher-gfxinfo-1380.txt` | No tuning changed |
| UI-thread CPU during QS/launcher gestures | SystemUI main 13.3% average / 43.1% peak one-second interval; Trebuchet main 3.3% / 6.5%; Trebuchet RenderThread 4.6% / 9.6%; SurfaceFlinger main 1.7% / 4.7% | **GEÇİCİ DOĞRULANDI** | `qs-black-thread-counters-1380.txt` | None |

The Android `top` on this build accepts `-H` but not the older `-t -n -d`
syntax. Per-thread `/proc/<pid>/task/*/{stat,comm}` deltas were used instead.
None of the sampled SystemUI, Trebuchet, RenderThread, or SurfaceFlinger
threads approached 100% for a one-second sample; the capture does not prove a
single-thread CPU ceiling. The render work is still slow: launcher p90 is about
95 ms and slow issue-draw-command counters are high.

### Hardware acceleration and renderer path

Source manifests enable `android:hardwareAccelerated` for SystemUI,
Trebuchet, and Settings; the running StatusBar window also carries
`FLAG_HARDWARE_ACCELERATED`. `debug.hwui.renderer` and
`ro.config.disable_hw_accel` are empty, and the latter has no consumer in this
CM13 source. Trebuchet and Settings map `libhwui.so`,
`/system/lib/egl/libEGL_adreno200.so`, and
`/system/lib/egl/libGLESv2_adreno200.so`; HWUI cache state is present in their
gfxinfo reports. Their GPU-backed HWUI path is **DOĞRULANDI**. SystemUI maps
`libhwui.so` and the system EGL wrapper but no Adreno vendor EGL/GLES library;
gfxinfo reports zero frames/caches for its visible StatusBar. The manifest and
window request hardware acceleration, but the actual SystemUI draw backend is
not proven. Software fallback remains a hypothesis, not a confirmed finding.

While Quick Settings was expanded, SystemUI mapped `libEGL.so`,
`libGLES_trace.so`, GLES wrappers, and `libhwui.so`, but no Adreno vendor EGL or
GLES library. Its gfxinfo counters still remained zero. This leaves SystemUI's
draw backend unresolved; the capture alone does not prove software-canvas
fallback. No renderer property was changed.

The requested properties are not all live runtime controls. CM13 source reads
the cache and pixel-buffer `ro.hwui.*` values while creating the HWUI caches;
changing them needs a boot-time property change and renderer recreation. The
active build has none of them set. Runtime gfxinfo reports the defaults:
texture cache 24 MiB, layer cache 16 MiB, path cache 4 MiB, and text drop-shadow
cache 2 MiB. Adreno 200's reported GLES extension list has no pixel-buffer
object extension, and `Caches.cpp` enables PBOs only when that extension is
present, so `ro.hwui.use_gpu_pixel_buffers` cannot enable PBOs on this path.
There was no safe live A/B/A for these read-only properties; no reboot, build,
or system-property override was attempted.

`debug.hwui.render_dirty_regions` is read when HWUI constructs its EGL manager.
With Trebuchet restarted for each leg, true/false/true gave p90 97/97/97 ms,
janky 100/99.81/100%, missed-vsync 374/376/380, slow issue-draw 494/482/496,
and bitmap uploads 5/10/6. This is no repeatable gain; the property is left at
empty/default (which evaluates to `true`). The A/B/A capture is `hwui-dirty-ababa.txt` and
the three `hwui-dirty-*-gfxinfo.txt` files.

Settings scrolling produced only 31 valid recent framestats rows (the ring's
captured sample was shorter than 120): p50/p90/p99 41.32/47.57/223.41 ms;
summary counters over the longer run were 734 rendered, 715 janky, 348
missed-vsync, 507 slow-UI, 6 bitmap-upload, and 640 slow-draw-command frames.
This is not an isolated shadow/elevation A/B. The visible Settings and QS trees
contain elevation/shadow-capable surfaces, but no safe per-view runtime switch
isolates their cost. **TEST EDİLMEDİ** for shadow-specific cost.

| Experiment | Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- | --- |
| HWUI dirty-region preservation | true→false→true: p90 97→97→97 ms; draw counters 494→482→496 | **GEÇİCİ DOĞRULANDI** | `hwui-dirty-ababa.txt` | Empty/default restored (effective true) |
| HWUI cache-size/PBO properties | unset/default → no live change; defaults 24/16/4/2 MiB and PBO unsupported by reported extension set | **SADECE KAYNAKTA** | CM13 `frameworks/base/libs/hwui/{Properties.h,Caches.cpp,TextureCache.cpp,LayerCache.cpp,PathCache.cpp,TextDropShadowCache.cpp}`; current gfxinfo captures | No change made |
| Settings shadow/elevation | no isolated A/B available; 31 valid rows and 734 cumulative rendered frames | **TEST EDİLMEDİ** | `settings-shadow-observation-1380-gfxinfo.txt`, `settings-ui-hierarchy-1380.xml` | None |

### Kernel time, zcache, and GPU clock source

There was no Asphalt process in the 1380 MHz QS capture; its game-scene CPU
split was therefore **TEST EDİLMEDİ** in this baseline. The contemporaneous
launcher/QS thread measurements above are the available CPU evidence. The
current boot has `CONFIG_ZCACHE=y`, `CONFIG_CLEANCACHE=y`, and `CONFIG_ZRAM=y`
in `/proc/config.gz`; the command line has neither `nocleancache` nor `zcache`,
`/sys/module/zcache` and its parameters are absent, and no zcache runtime
control exists in the built-in source. The source sets `zcache_enabled=1` and
`use_cleancache=1`; `nocleancache` is an `__setup` boot argument, not a
`module_param` or sysfs control. Runtime A/B/A is unavailable. The current
capture has 72 KiB zram swap use and no zcache warning in this boot's dmesg;
the earlier boot's zbud warnings do not establish a current frame-time cause.
An optional `nocleancache` boot-argument comparison can be proposed for a
separately authorized boot-image test; it was not applied.

GPU source review explains why requested clocks stayed at 245.76 MHz. The
MSM7x27A board platform data exposes only 245.76, 200, and 100 MHz GPU OPPs.
KGSL rounds each platform OPP and its `max_gpuclk` control chooses only among
those entries; the clock is an `FS_GFX3D` PCOM-managed clock, not the CPU's
PLL4/ACPU divider. `pc_clk_round_rate()` returns the request without a local
divider table, then `pc_clk_set_rate()` sends `PCOM_CLKCTL_RPC_SET_RATE` to the
remote firmware, which may round it. The local source defines no 250/300 MHz
GPU OPP or validated voltage/PLL change. The live `gpuclk` and `max_gpuclk`
both read 245760000 Hz. This is why a userspace request cannot create a new
frequency step; no GPU overclock was applied.

| Item | Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- | --- |
| zcache runtime disable | enabled by built-in defaults → no runtime interface; `nocleancache` is boot-only | **SADECE KAYNAKTA** | `zcache-runtime-1380.txt`; `drivers/staging/zcache/zcache-main.c` | No runtime change |
| zcache effect on Asphalt frame time | no 1380 MHz game process → no game A/B/A | **TEST EDİLMEDİ** | `zcache-runtime-1380.txt` | No game scene launched |
| GPU clock | 245.76 MHz readback → unchanged; source exposes 245.76/200/100 MHz and PCOM clock control | **DOĞRULANDI** | `game-live-knobs.txt`; `devices-msm7x27a.c`, `kgsl_pwrctrl.c`, `clock-pcom.c` | No change made |
| 1380 MHz GPU readback | 245.76 MHz `gpuclk` and `max_gpuclk` → same with CPU max 1380 MHz | **DOĞRULANDI** | `gpu-clock-1380.txt` | No change made |
| Kernel threads during expanded QS | kswapd0/kgsl-3d0/mmcqd0/mmcqd1 each 0 CPU ticks over 5 s; system time 30/507 ticks (5.9%) | **GEÇİCİ DOĞRULANDI** | `kernel-thread-delta-qs-1380.txt` | No change made |

### Scheduler and I/O A/B/A results

Each A/B/A kept the 1380 MHz maximum, `ondemand`, 0.5x animation scale, and
the same warmed launcher horizontal-swipe script. No trial was retained.

| Setting | Before → B → after (numbers) | Label | Evidence | Rollback |
| --- | --- | --- | --- | --- |
| ondemand `up_threshold` | 90→80→90; p90 101/97/97 ms, janky 99.11/100/100%; no repeatable gain | **GEÇİCİ DOĞRULANDI** | `ondemand-upthreshold-ababa.txt` | 90 restored |
| `sampling_rate` | 25,000→10,000→25,000 µs; p90 97/97/97 ms; missed-vsync 336/351/354 | **GEÇİCİ DOĞRULANDI** | `sampling-rate-ababa.txt` | 25,000 restored |
| `sampling_down_factor` | 4→2→4; p90 97/97/97 ms; B p95 105 vs A1/A2 101 ms | **GEÇİCİ DOĞRULANDI** | `sampling-down-factor-ababa.txt` | 4 restored |
| `io_is_busy` | 1→0→1; p90 97/97/97 ms; B uploads 22 vs A1/A2 7/4 and p95 105 ms | **GEÇİCİ DOĞRULANDI** | `io-busy-ababa.txt` | 1 restored |
| mmcblk0 scheduler | zen→deadline→zen; p90 97/97/97 ms | **GEÇİCİ DOĞRULANDI** | `io-scheduler-valid-ababa.txt` | zen restored; mmcblk1 remained zen |
| read-ahead | 128→256→128 KiB on both mmc devices; p90 97/97/97 ms | **GEÇİCİ DOĞRULANDI** | `readahead-ababa.txt` | 128 restored |
| touch CPU boost | no `/sys/module/cpu_boost`, boostpulse, or touch-boost node found | **TEST EDİLMEDİ** | sysfs inventory in session record | No change |
| scheduler/RenderThread priority | QS samples show SF <5%, Trebuchet RenderThread peak <10%, SystemUI main peak 43%; no sustained saturated thread | **TEST EDİLMEDİ** | `qs-black-thread-counters-1380.txt` | No nice/chrt change |

### Persistent state and packaging decision

| Item | Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- | --- |
| CPU baseline | source/device max 1360→1380 MHz user change; runtime max 1,380,000 kHz | **DOĞRULANDI** | `baseline-1380-state.txt`; hashes in `PORTING_NOTES.md` | User-controlled protected setting |
| Animation scale | user preference 0.5x → remains 0.5x; no performance claim | **DOĞRULANDI** | live Settings Global values | Set all three Global scales to 1.0 if desired |
| Email / Exchange | enabled→`disabled-user` for user 0 | **DOĞRULANDI** | `pm list packages -d` device check | `pm enable --user 0 com.android.email`; `pm enable --user 0 com.android.exchange` |
| Other packages | unchanged; no other app/service disabled | **DOĞRULANDI** | device package state | None |
| perf tuning ZIP | no winning tuning values → no tuning/rollback ZIP created | **TEST EDİLMEDİ** | all A/B/A tables above | No tuning ZIP to install |

There is no winning runtime tuning to package. The persistent `pm disable-user`
choices are separate from init.d and are reversible with the commands above.
No test-only governor, scheduler, read-ahead, `io_is_busy`,
`sampling_down_factor`, or dirty-region value remains active; `up_threshold=90`,
`sampling_rate=25000`, `sampling_down_factor=4`, `io_is_busy=1`, mmcblk0/mmcblk1
scheduler `zen`, and read-ahead 128 KiB were verified after the trials.

## USB debugging follow-up prepared (not installed)

CM13 `SystemServer.java` starts `UsbService` only if PackageManager reports
`android.hardware.usb.host` or `android.hardware.usb.accessory` at lines
873–878. The running image has neither feature and has no
`/system/etc/permissions/android.hardware.usb.accessory.xml`; its `usb`
Binder service is absent. The proposed device fix adds a minimal accessory
feature XML through `device.mk`, allowing SystemServer to publish `UsbService`
on the next image boot. This also advertises accessory-mode support to
PackageManager and can make accessory-aware apps available. It does not add a
USB accessory HAL or guarantee that physical accessory sessions work. It may
change USB service initialization and broadcasts, so verify ADB, MTP/PTP, USB
state, and normal device boot after a future authorized install.

The clear-authorizations callback in Settings dereferences both the Binder
service and `IUsbManager` without null checks. A separate source patch now logs
and exits if either is absent; this prevents the Settings crash but cannot
restore RSA authorization prompts while `UsbService` is absent. The patch
passes `patch --dry-run` against the read-only CM13 source. The product XML and
TWRP packages are prepared, but no source under `/srv/android/cm13` was edited,
no package or ZIP was flashed, and no reboot occurred.

The install and rollback TWRP ZIPs are in
`/tmp/opencode/kylessopen-usb-accessory-artifacts/`; both pass `unzip -t` and
their updater scripts begin with `ui_print("NothingnessN");`. The install
asserts `ro.product.device=kylessopen`, mounts the verified current system
partition `/dev/block/mmcblk0p16`, installs the XML as root:root 0644 with
`system_file` label, and unmounts. The rollback removes the XML; the current
running image was checked and the target file is absent. ZIP hashes are in the
artifact directory's `SHA256SUMS`. `device.mk` packaging takes effect only in a
future product build. Applying either ZIP requires a TWRP write/reboot and was
not done.

Packaging correction: the first ZIPs omitted TWRP's required
`META-INF/com/google/android/update-binary`; `unzip -t` alone did not catch
that. Both artifacts were rebuilt with the 615108-byte updater binary from the
existing `kylessopen-wifi-t19.zip` package (binary SHA-256
`da4f75db55ab60d966bb0748b019d6021ab87adcc0397891dc1c054581044640`). The
current install/rollback ZIP hashes are recorded in `SHA256SUMS`; both
archives now contain the binary and pass ZIP integrity checks. Neither package
has been installed.

| Item | Before → prepared | Label | Evidence | Rollback |
| --- | --- | --- | --- | --- |
| USB accessory feature | no feature XML / no USB Binder service → device.mk copy rule, XML, install and rollback ZIP prepared | **SADECE KAYNAKTA** | `device/samsung/kylessopen/device.mk`; `configs/permissions/android.hardware.usb.accessory.xml`; `/tmp/opencode/kylessopen-usb-accessory-artifacts/` | Rollback ZIP deletes the XML |
| Settings clear-key null guard | unguarded service dereference → patch checks Binder and interface for null | **SADECE KAYNAKTA** | `device/samsung/kylessopen/patches/frameworks-base-usb-debugging-service-null-guard.patch` | Do not apply until rebuilding Settings |
| USB feature runtime | feature absent → no install/reboot; behavior unchanged | **TEST EDİLMEDİ** | `usb-service-runtime-1380.txt` | Nothing installed |

## 2026-12-18 USB accessory post-install check (user installed and rebooted)

The user installed the accessory ZIP and rebooted. ADB is still connected over
USB. PackageManager lists `android.hardware.usb.accessory`, the `usb` Binder
service is present, and `dumpsys usb` reports the gadget connected/configured
with ADB and adbd connected. `/system/etc/permissions/android.hardware.usb.accessory.xml`
is `root:root`, mode 0644, and has the `system_file` SELinux label. The system
partition is mounted read-only now. No write, reboot, or UI interaction was
performed by this check.

Logcat records `Starting com.android.server.usb.UsbService$Lifecycle` at boot
and no UsbService/UsbDeviceManager failure, fatal exception, or system_server
death in the retained boot log. `system_server` is alive and
`sys.boot_completed=1`. Boot progress reaches `ams_ready` 45.827 seconds after
`boot_progress_start`; no matched pre-install boot timing exists, so any boot
time change is **TEST EDİLMEDİ**. `dumpsys usb` reports that optional system
key file `/adb_keys` is absent; the USB debugging service is running, a
per-user key entry is present, and the current host is authorized. This is not
accompanied by an ADB/service failure.

The active USB gadget function list is `adb` only; `mCurrentAccessory` is null
and the USB service reports no port objects. This capture therefore does not
verify MTP or USB mass-storage mode. The kernel's USB power supply reports
`online=1`, and battery sysfs reports `Charging` at 100%; charging-rate or
notification behavior was not assessed. Ask the user what notification and
charging behavior they see with the cable connected before marking those
observations complete.

The user's intermittent-stutter report was checked with the current
Trebuchet gfxinfo aggregate: 205 frames, p90 97 ms, p95 109 ms, p99 121 ms,
173 janky frames. The earlier 1380 MHz controlled capture had p90 95 ms, but
the current aggregate is not a matched interaction or a before/after test; it
cannot confirm a smoothness improvement or attribute stutter to UsbService.
No UI test steps (USB debugging toggle, revoke authorizations, or cable
reconnect) were run. These remain pending explicit user approval because they
can interrupt ADB. The Settings null-guard patch is still not in the installed
build.

| Item | Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- | --- |
| USB/ADB service | no accessory feature or USB Binder → feature listed, USB service running, ADB connected/configured | **DOĞRULANDI** | `usb-service-postinstall-1380.txt` | Install rollback ZIP, then user reboot |
| XML ownership and mode | absent → root:root 0644, `system_file` label | **DOĞRULANDI** | `usb-service-postinstall-1380.txt` | Rollback ZIP deletes XML |
| USB service boot logs | service absent before install → lifecycle start logged; no matching service failure or system_server crash found | **GEÇİCİ DOĞRULANDI** | `usb-service-postinstall-1380.txt` | Rollback ZIP, then user reboot |
| Boot-time difference | no comparable pre-install timing → ams_ready at 45.827 s after boot start | **TEST EDİLMEDİ** | `usb-service-postinstall-1380.txt` | Not applicable |
| MTP / USB storage | current gadget function `adb` only → MTP/storage not confirmed | **TEST EDİLMEDİ** | `usb-service-postinstall-1380.txt` | User observation; rollback if broken |
| USB charging | USB power online and battery status Charging at 100% → current charging detected | **GEÇİCİ DOĞRULANDI** | `usb-service-postinstall-1380.txt` | User observation needed for notification/rate |
| Intermittent launcher stutter | user reports occasional stutter; current uncontrolled p90 97 ms vs prior controlled p90 95 ms | **TEST EDİLMEDİ** for improvement/attribution | `usb-service-postinstall-1380.txt`; 1380 MHz baseline above | No tuning changed |
| USB debugging UI flow (a–c) | no steps run → awaiting explicit approval | **TEST EDİLMEDİ** | User-directed approval gate | If approved, prepare ADB key recovery before step (b) |

## 2026-12-18: Settings/EGL crash, mobile data and Bluetooth analysis

Read-only investigation on the installed 2026-12-13 userdebug build and
`3.0.101-KarmaKernel-gab38cdf-dirty`. No ROM or kernel was built, no partition
was written, no ZIP was installed, no reboot or UI setting was changed by this
session, and no fix was applied. Evidence was captured under
`~/ky-evidence/session-20261218/`; raw logs, addresses, subscriber identifiers
and device addresses are not committed. Protected kernel hashes were
rechecked in `/srv/android/cm13/kernel/samsung/kylessopen` and are unchanged:
`melfas_ts.c af0cf045...`, `acpuclock-7201.c 050dc76c...` and
`arch/arm/mach-msm/Kconfig b5b5b2f5...`. The installed `/system/lib/libgui.so`
SHA-256 `c58686ea...` equals the `/srv/android/cm13/out/.../libgui.so` build
output.

### 1. Settings/application crash on repeated selection

**Crash signature.** All retained RenderThread tombstones (Trebuchet,
Messaging, Settings) show the same fault: SIGSEGV at `pc eaffffbe`, frame
`eglsubAndroid.so + 0x2ff3`, `libEGL_adreno200.so eglFreeSurface+116`,
`eglDestroySurface`. The other two tombstones in the `/data/tombstones` set
were diagnostic SIGPIPE crashes from shell pipelines, not app crashes.

**Root cause chain (source plus disassembly plus logcat evidence).**
`eglsubAndroid.so`'s surface-destroy callback loads the current
`ANativeWindowBuffer*` from its surface state at `+0xa0`, cancels it through
the window and calls its `common.decRef` function pointer at `+0x1c`. That
slot is filled only by the deprecated window `dequeueBuffer_DEPRECATED` hook.
In `frameworks/native/libs/gui/Surface.cpp`,
`Surface::hook_dequeueBuffer_DEPRECATED` calls `Surface::dequeueBuffer(&buf,
&fenceFd)` but then copies the local `buf` into `*buffer` and returns
`result` even when `dequeueBuffer` failed. `Surface::dequeueBuffer` returns
early on error without setting `*buffer` or `*fenceFd`; the local `buf` is
therefore uninitialized stack data, and the hook writes it directly into the
EGL subdriver's `+0xa0` current-buffer slot.

The triggering sequence in the Settings logcat at 23:54:17-18 was:
`BufferQueueProducer` reports `min undequeued buffer count (1) exceeded` and
`allocateBuffers: slot 0 without buffer is not FREE`; a stale
`getSlotFromBufferLocked: unknown buffer` follows; the deprecated dequeue
path fails (`Adreno200-EGLSUB: <DequeueBuffer:420>: dequeue native buffer
fail: Function not implemented`); `swapBuffers` gets `EGL_BAD_ALLOC`; libhwui
destroys the EGL surface; eglsub destroy treats the uninitialized buffer as
valid, calls `cancelBuffer` (producing the unknown-buffer log) and then
dereferences `[garbage + 0x1c]`. The garbage value happened to be a pointer
into `libEGL_adreno200.so`; the value at its `+0x1c` offset was `0xeaffffbf`,
so the call target became `0xeaffffbe`, the observed fault PC.

Disassembly of the installed `libgui.so` (pulled copy matches the `/srv` build
output) confirms the defect in shipped code: after the ENOSYS/ENOTTY or
successful fence-wait path it loads the uninitialized stack slot
(`ldr r0, [sp, #12]`) and stores it to `*buffer` without checking the
`dequeueBuffer` result. The uncommitted `/srv` `Surface.cpp` modification
(`frameworks-patches/0002`, Continue on unsupported legacy fence wait) is
what this installed library contains, but the uninitialized write exists in
the upstream hook as well, so the error-path guard is required regardless of
0002.

**Prepared fix (not applied, not compiled).**
`device/samsung/kylessopen/patches/frameworks-native-surface-deprecated-dequeue-error-guard.patch`
is incremental on top of `frameworks-patches/0002` (the current `/srv` source
state). It initializes `buf = NULL`, returns immediately when `dequeueBuffer`
fails or yields `NULL` (closing any returned fence fd and never touching
`*buffer`), and publishes `*buffer` only after a successful fence wait,
returning `OK`. The patch passed `patch --dry-run` and a test application on a
temporary copy; no Android build or device test was done. `libgui` must only
be rebuilt and packaged after user approval.

**Possible relation to the USB work.** The same Settings
pause/recreate/surface-teardown path is exercised by Bluetooth settings
subpages, DataUsage/SubSettings and any Settings screen transition that
destroys an EGL surface under buffer starvation. USB mode selection also
tears down and recreates Settings surfaces, so the USB-mode crash may share
this root cause. This is only a possible relation; the USB work, its ZIPs and
patches were not touched or re-tested here.

### 2. Mobile data: EDGE is up, but only through the legacy WAP proxy APN

**Runtime state.** Mobile data is enabled and the default network is
`MOBILE[EDGE]`, state `CONNECTED/CONNECTED`, extra `vflive`, interface
`rmnet0` with an IPv4 address, gateway and DNS servers. `everValidated` and
`lastValidated` are both false. Network validation repeatedly requests
`http://connectivitycheck.gstatic.com/generate_204` through the HTTP proxy
from the active APN and gets `SocketException: recvfrom failed: ECONNRESET`,
so `ConnectivityService` logs `validation failed` each time. No global HTTP
proxy is set in settings; the proxy comes from the APN.

**APN selection sequence.** In `logcat -b radio`, the primary APN
`Vodafone TR` (`internet`, carrier numeric 286-02, protocol `IPV4V6`, RIL
request auth type 0) is tried first at 23:53:47 and again after a 5.5 s retry:
both `SETUP_DATA_CALL` responses return `status=65535` / `ERROR_UNSPECIFIED`
with no interface or addresses, and QMI shows a failure response without a
route lookup. `DcTracker` then tries the next APN, `Vodafone Live`
(`vflive`, protocol `IP`, auth type 3, configured HTTP proxy). That request
returns `status=0`, `cid=0 active=2 type=IP ifname=rmnet0` with addresses,
gateway and DNS, and `onDataSetupComplete: success apn=vflive`. Preferred APN
is null. `/data/misc/apns-conf.xml` does not exist; the installed
`/system/etc/apns-conf.xml` (version 8) contains the same four 286-02 rows
seen in `telephony.db`.

**Direct connectivity test.** On the live `vflive` connection, `ping 8.8.8.8`
succeeded 2/2 (about 466-583 ms), DNS resolved `connectivitycheck.gstatic.com`
to an address, and a direct HTTP GET of `/generate_204` to that host on port
80 returned `HTTP/1.0 204 No Content`. The same request sent through the APN
proxy returned nothing, matching the `ECONNRESET` validation failures. Thus
the radio data path and direct Internet access work on the fallback APN; the
only reason Android reports no connectivity is that its validation traffic is
forced through the WAP proxy, after the primary `internet` APN failed RIL
setup. Comparing the two APN requests, the failing primary request differs in
protocol (`IPV4V6` versus `IP`) and auth type (0 versus 3); both arguments are
used as the working values in the prepared APN change.

**Prepared fix (not applied, not flashed).**
`device/samsung/kylessopen/patches/vendor-cm-apns-vodafone-tr-data.patch`
changes the 286-02 entries in `vendor/cm/prebuilt/common/etc/apns-conf.xml`:
`Vodafone TR` gets `protocol="IP" roaming_protocol="IP" authtype="3"`, and the
`Vodafone Live` fallback has its proxy/port cleared so it also uses direct
Internet if ever selected. XML version stays 8 to match the framework
resource version. TWRP packages were prepared under
`/tmp/opencode/kylessopen-apn-data-artifacts/`:
`kylessopen-apn-data-install.zip` and `kylessopen-apn-data-rollback.zip`
(both contain the 615108-byte updater binary used by the earlier packages,
first command `ui_print("NothingnessN");`, device assert, ZIP integrity
passed, payload and package hashes in `SHA256SUMS`). The install package
mounts `/system` and `/data`, replaces
`/system/etc/apns-conf.xml` with root:root 0644 `system_file`, and deletes
`telephony.db` plus its journal/WAL/SHM files so TelephonyProvider rebuilds
the APN database from the patched file on reboot; any user-edited APNs in
that database are lost. The rollback package restores the original APN file
and deletes the database files again for a rebuild. Neither package was
installed and no APN was edited on the running device.

### 3. Bluetooth: discovery completes without results; controller configuration missing

**Runtime state.** Bluetooth is enabled and ON (state 12), with no bonded
devices. During the live capture the Bluetooth settings screen was foreground
and two discovery cycles ran (about 12.7 s each, `DISCOVERY_STARTED` then
`DISCOVERY_FINISHED`) with no inquiry-result/device-found entries and no
pairing attempt, so pairing was never reached in this capture. The native
stack logged `bt_btif: bte_scan_filt_param_cfg_evt, 1` at scan start/stop;
this is a failed BLE scan-filter configuration event and is not by itself
proof of the classic inquiry failure. Earlier validation already observed
BCSP/HCI startup, a manually advanced ON state and `inquiry complete
status=0` with zero inquiry results, plus a visible PC that saw neither the
phone nor appear in its scan.

System state: `rfkill0` type `bluetooth` state `1`, `/dev/ttyHS0` owned by
bluetooth, `/proc/bluetooth/sleep/proto` shows proto 1, serial-hs clock is 1,
and dmesg repeatedly reports active wake locks `bluesleep` and
`msm_serial_hs_dma` while Bluetooth is on. `init.svc.btmac` is `stopped`
(oneshot service finished) and `/data/misc/bluedroid/bdaddr`, the path in
`ro.bt.bdaddr_path`, is 0 bytes. `bt_config.conf` stores the CSR default
address under `[Adapter] Address` rather than a modem-NV address, while the
adapter reports a different address; actual addresses are withheld. No
`/data/misc/bluetooth/logs` snoop file exists and `persist.bluetooth.btsnooplogmode`
is unset. The installed `libbt-vendor.so` matches the `/srv` build output
(contains `BCSP link established` / `CSR UART initialization failed`), so the
source-built bridge is what is running.

**Source findings.** `device/samsung/kylessopen/libbt-vendor/bt_hardware.c`
opens `ttyHS0` raw at 115200 baud with odd parity and no flow control, then
runs only BCSP link establishment. It has no CSR BCCMD PS-store load
(`bccmd psload -r` in the reference init script), no switch to 3 Mbaud with
flow control, and no UART host-wake/sleep setup. `bt_vendor_qcom.c` returns
`BT_VND_OP_FW_CFG` success whenever the bridge thread is running, returns
`BT_VND_OP_LPM_SET_MODE` success unconditionally, and stores
`bt_vendor_local_bdaddr` without ever applying it to the controller.
`btmac/btmac.c` reads the Bluetooth MAC from modem NV via oncrpc and writes
the bdaddr file, but the live file is empty, so the controller is left with
its default/unprovisioned address. These are the same source gaps recorded in
the earlier Bluetooth section and remain **SADECE KAYNAKTA**; no Bluetooth
source or runtime setting was changed in this session.

**What is needed next.** The missing CSR PS configuration (RF patches, 19.2
MHz analog clock, UART host-wake and sleep settings) and controller address
provisioning are the leading candidates for zero inquiry results and the
persistent `bluesleep` wake lock, but implementing them requires a vendor
bridge change with bounded BCCMD responses, RAM-only PS load and verified
HCI address write, followed by a build and a physical discovery/pairing test.
That implementation, build and TWRP package require user approval before
starting.

| Item | Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- | --- |
| Settings/Trebuchet EGL crash | repeated-selection render-thread crash with uninitialized buffer pointer → error-path guard patch prepared, not applied/compiled | **SADECE KAYNAKTA** | `device/samsung/kylessopen/patches/frameworks-native-surface-deprecated-dequeue-error-guard.patch`; `~/ky-evidence/session-20261218/{eglsub-full.dis,egldrv-freeSurface-arm.txt,tombstone_07.txt,tombstones-summary.txt,libgui-device.so,logcat-all-boot.txt}` | Revert patch and rebuild `libgui`; nothing installed |
| USB-mode crash relationship | possible shared Settings surface-teardown/buffer-starvation path → noted, not investigated | **TEST EDİLMEDİ** | Same EGL evidence; USB work untouched | Not applicable |
| Mobile-data root cause | primary APN fails (`IPV4V6`, auth 0), fallback WAP-proxy APN connects but validation resets → direct HTTP 204 works and fix values identified | **GEÇİCİ DOĞRULANDI** | `logcat-radio-boot.txt`, `logcat-all-boot.txt`, `connectivity.txt`, `net-ip.txt`, `carriers-db.txt`, live ping/DNS/direct-HTTP tests | No device change made |
| Mobile-data APN fix | broken 286-02 APN/proxy entries → source patch and install/rollback ZIPs prepared, not applied | **SADECE KAYNAKTA** | `device/samsung/kylessopen/patches/vendor-cm-apns-vodafone-tr-data.patch`; `/tmp/opencode/kylessopen-apn-data-artifacts/` | Rollback ZIP restores original APN file and rebuilds APN DB |
| Mobile-data runtime verification | not installed → no post-fix validation test | **TEST EDİLMEDİ** | None; live tests were read-only | Nothing installed |
| Bluetooth discovery | ON with zero inquiry results, repeated discovery start/finish, no pairing reached → missing PS/baud/BD_ADDR configuration identified in source | **SADECE KAYNAKTA** for PS/baud/BD_ADDR gaps; **GEÇİCİ DOĞRULANDI** for zero-result symptom | `dumpsys-bt.txt`, `logcat-live-0018.txt`, `dmesg-boot.txt`, `bt-files.txt`, `props-bt.txt`, `dumpsys-bt.txt`; `libbt-vendor/{bt_hardware.c,bt_vendor_qcom.c}`, `btmac/btmac.c` | No BT change made; BT remains as installed |
| Bluetooth pairing | no device ever found/pair attempt → pairing untested | **TEST EDİLMEDİ** | Live discovery capture | Not applicable |

## 2026-12-18 follow-up: EGL guard audit and Bluetooth CM11 reference diff

No build, flash, reboot, `/system` write, NV/PS write or runtime setting
change was made in this follow-up; device checks were read-only. The protected
kernel hashes are unchanged (`melfas_ts.c af0cf045...`, `acpuclock-7201.c
050dc76c...`, `arch/arm/mach-msm/Kconfig b5b5b2f5...`). Local `Surface.cpp`
and `HWComposer.cpp` edits under `/srv/android/cm13` were not modified or
committed.

### 1. EGL guard patch: error-path audit, trigger and expected effect

**(a) Error-path audit (`SADECE KAYNAKTA`; not compiled or run on device).**
The patched `Surface::hook_dequeueBuffer_DEPRECATED` in
`device/samsung/kylessopen/patches/frameworks-native-surface-deprecated-dequeue-error-guard.patch`
initializes `buf = NULL` and checks `result != OK || buf == NULL` immediately
after `Surface::dequeueBuffer`. `Surface::dequeueBuffer` returns `result` on
`IGraphicBufferProducer::dequeueBuffer` failure without writing `*buffer`, and
returns on invalid slot or failed `requestBuffer` (the latter already calls
`cancelBuffer(buf, fence)`); it writes `*buffer` only after a successful
dequeue and fence dup. Therefore the guard does not need a second
`cancelBuffer` on that early error: no slot is held in the returned-error cases
and no out pointer is published. The guard closes `fenceFd` when non-negative
and returns `result` (or `FAILED_TRANSACTION` if `buf` is NULL). The separate
`waitResult != OK` branch runs only after a valid dequeue, calls
`cancelBuffer(buf, -1)`, does not publish `*buffer`, and returns `waitResult`.
The `ENOSYS`/`ENOTTY` fence fallback also runs only after a valid dequeue and
publishes a valid buffer with `return OK`. The non-deprecated
`hook_dequeueBuffer` calls `c->dequeueBuffer(buffer, fenceFd)` directly and
writes only through `Surface::dequeueBuffer`'s success path, so the deprecated
hook was the only path that published an uninitialized pointer.

In eglsub disassembly, `DequeueBuffer` passes `surface+0xa0` as the out
pointer to the deprecated hook; on a non-zero return it logs
`dequeue native buffer fail: <strerror>` and returns 0, leaving the slot as
it was. `DestroySurface` at `0x2fa6` loads `surface+0xa0` and skips all buffer
cancel/`decRef` work when it is NULL. With the guard, a failed dequeue leaves
the slot NULL instead of writing stack garbage, so the `pc=eaffffbe` crash in
`decRef` at buffer offset `+0x1c` is removed. This is a **source and
disassembly** conclusion; runtime safety remains **TEST EDİLMEDİ**.

**(b) Immediate trigger and remaining starvation.** `Layer::onFirstRef` sets the
default max buffer count to 3 (triple buffering is not disabled for this
target). `BufferQueueCore::getMaxBufferCountLocked(async=false)` therefore
returns 3 and `getMinUndequeuedBufferCountLocked` returns 1. Once a buffer has
been queued, `BufferQueueProducer::waitForFreeSlotThenRelock` computes
`newUndequeuedCount = maxBufferCount - (dequeuedCount + 1)`. The fatal log
`min undequeued buffer count (1) exceeded (dequeued=2 undequeued=0)` means two
of the three slots were already in `DEQUEUED` state and the requested dequeue
would have left zero undequeued; the producer returns `INVALID_OPERATION`
(`-ENOSYS`, which eglsub prints as `Function not implemented`). The immediate
trigger is **DOĞRULANDI** by `BufferQueueProducer.cpp` and the
`23:54:18.661` log sequence. Why two slots were already `DEQUEUED` is not yet
proven: earlier entries `allocateBuffers: slot 0 without buffer is not FREE`
(`23:54:16.822`) and `getSlotFromBufferLocked: unknown buffer` (`23:54:17.365`,
`23:54:18.663`) show slot bookkeeping was already inconsistent before the
fatal dequeue, likely from an earlier failed dequeue/resize/teardown path not
yet isolated; that upstream cause is **TEST EDİLMEDİ**.

The guard prevents the SIGSEGV only. It does not free the two leaked
`DEQUEUED` slots or make the third dequeue succeed. If the same sequence
recurs, the patched logcat will still show an `ALOGE` from the guard,
`eglsub`'s `dequeue native buffer fail: Function not implemented`, and the
caller's `EGL_BAD_ALLOC`/swap failure; the app may drop frames, stall or show a
blank surface, but RenderThread should survive. Persistent occurrence of the
error after the fix is therefore a separate starvation finding, not a failure
of the pointer guard. The exact user-visible frame-loss/stutter impact is
**TEST EDİLMEDİ** until the rebuilt `libgui.so` is run.

**(c) Planned Docker-only validation (commands given to the user, not run by the
agent).** Back up the installed-matching
`/srv/android/cm13/out/target/product/kylessopen/system/lib/libgui.so`
(SHA-256 `c58686ea...`) under `/tmp/opencode/egl-fix/backup/`, then run the
existing `cm13build:14.04` container with
`/tmp/opencode/egl-fix/Surface.cpp.new` bind-mounted read-only over
`frameworks/native/libs/gui/Surface.cpp` and build only
`mmm frameworks/native/libs/gui -j2`. `Surface.cpp.new` equals the current
`/srv` file plus the new guard patch (diff verified) and is newer than the
existing `Surface.o`; the bind mount prevents any write to the `/srv` source
tree. After the build, only the resulting `libgui.so` is to be packaged into a
single-file TWRP install ZIP plus a rollback ZIP carrying the backed-up
original; neither ZIP exists yet and nothing was installed. The `/srv`
uncommitted `Surface.cpp`/`HWComposer.cpp` state remains untouched.

### 2. Bluetooth: CM11 reference versus current CM13

**Reference scope.** The working reference examined is the CM11 device tree
`KylessPAC/android_device_samsung_kylessopen` at commit
`666fc991859d2e119d021d88fd8454b8f4e82fcd` (files under
`/tmp/opencode/bt-ref/`, cross-checked against the earlier
`~/ky-evidence/session-20261217/kk-*` copies). No stock GT-S7560 ROM dump,
stock ramdisk, or stock vendor image was found locally, so any stock-only
behaviour remains **TEST EDİLMEDİ**; the diff below is CM11-reference-based.

| Area | CM11 reference (commit `666fc991`) | Current CM13 | Label | Evidence |
| --- | --- | --- | --- | --- |
| Boot address/init | `init.qcom.rc` runs `system/bin/btnvtool -O` on boot, sets `ro.bt.bdaddr_path=/efs/bluetooth/bt_addr`, imports `init.qcom.bt.rc`, and starts `bt_init` running `/system/etc/init.bt.sh`; `hci0_up/down` follow `bluetoothd` state | No `btnvtool`, `init.bt.sh`, `init.qcom.bt.rc` or `hci0` services; `init.kylessopen.rc` has only permissions and a `btmac` oneshot under `class main`; `system.prop` sets `ro.bt.bdaddr_path=/data/misc/bluedroid/bdaddr` | **DOĞRULANDI** | `bt-ref/{ramdisk_init.qcom.rc,ramdisk_init.qcom.bt.rc,prebuilt_system_etc_init.bt.sh}`; `device/samsung/kylessopen/ramdisk/init.kylessopen.rc`, `system.prop` |
| Controller power and PS load | `init.bt.sh` writes `1` to `rfkill0/state`, runs `bccmd -t bcsp -d /dev/ttyHS0 -b 115200 psload -r /etc/PSConfig_7820_rev26.psr`, aborts on failure, then `hciattach -p /dev/ttyHS0 bcsp 3000000 flow` | `libbt-vendor/bt_hardware.c` powers via rfkill, opens `ttyHS0` at `B115200`, 8-bit odd parity, `CRTSCTS` cleared, raw BCSP only; no PS load, warm reset, 3 Mbaud switch or flow control; `bt_vendor_qcom.c` reports `FW_CFG` success from `bt_hardware_ready()` alone | **DOĞRULANDI** (source); runtime fix **TEST EDİLMEDİ** | `libbt-vendor/{bt_hardware.c,bt_vendor_qcom.c}`; `bt-ref/prebuilt_system_etc_init.bt.sh`; live `bt-files.txt`, `dmesg-boot.txt` |
| PS configuration content | `PSConfig_7820_rev26.psr`, 13,364 bytes ASCII, SHA-256 `783b4bac...`; 77 active assignments including `PSKEY_ANA_FREQ=4b00` (19.2 MHz), `PSKEY_UART_BITRATE=002D C6C0` (3,000,000), `PSKEY_UART_FLOW_CONTROL=082e`, `PSKEY_DEEP_SLEEP_STATE=0003`, `DEEP_SLEEP_USE_EXTERNAL_CLOCK=1`, `CLOCK_REQUEST_ENABLE=2`, `UART_HOST_WAKE_SIGNAL=0041`, `UART_HOST_WAKE=0001 0258 0096 0046`, `ENABLE_CLOCK_SWITCHING=1`, `LC_MAX_TX_POWER=0008`, RF calibration and patch keys | No `/system/etc/PSConfig*` in the tree or on the device; device has no `/persist` or `/efs/bluetooth` | **DOĞRULANDI** | `bt-ref/PSConfig_7820_rev26.psr`; `sha256sum`; `bt-files.txt`; live device check |
| `btnvtool -O` behaviour | Not a modem-NV writer: disassembly reads/writes `/persist/.bt_nv.bin` records (id 1 = 6-byte board address, id 2 = reference clock, id 3 = clock sharing), mode/ownership set for bluetooth; if the file is absent, `-O` seeds `lrand48` from `clock_gettime` and generates an address | Tool is absent; CM13 does not use `/persist/.bt_nv.bin` or `/efs/bluetooth/bt_addr`; `btmac` is the address path instead | **DOĞRULANDI** (static disassembly) | `bt-ref/btnvtool` (`readelf`, `.rodata`, Thumb disassembly); live device check |
| `bccmd` portability | CM11 `bccmd` (72,324 bytes, SHA-256 `63920c35...`) is dynamically linked and needs `libbluetooth.so` and `libbluetoothd.so`, plus libc/libstdc++/libm/liblog/libcutils | Those BlueZ libraries are not in the CM13 `/srv` vendor tree or `out/`; `PORTING_NOTES.md` lists the legacy BlueZ blobs as deferred (TEXTREL/ABI mismatch); no `bccmd` in build output | **DOĞRULANDI** | `bt-ref/bccmd` (`readelf -d`); `find vendor/samsung/kylessopen out/target/product/kylessopen`; `PORTING_NOTES.md:99-101` |
| BD address source | `ro.bt.bdaddr_path=/efs/bluetooth/bt_addr`; `btnvtool -O` writes only the separate `/persist/.bt_nv.bin`, so the reference does not prove how `/efs/bluetooth/bt_addr` is provisioned | `btmac` reads modem NV item `NV_BT_MAC_ADDRESS_I` via oncrpc and writes `/data/misc/bluedroid/bdaddr`; live file is 0 bytes root:root, service is `stopped`, `bt_config.conf` holds the CSR default address while the adapter reports a different address; `bt_vendor_local_bdaddr` is stored but never applied | **DOĞRULANDI** (file/source state); why `btmac` failed **TEST EDİLMEDİ** | `btmac/btmac.c`; `bt-files.txt`; `dumpsys-bt.txt`; `system/bt/btif/src/btif_core.c`; `bt_vendor_qcom.c` |

**Additional reference observations.** `btnvtool -O`'s random branch reads three
bytes from stack slots that are only written by the `-b` option in the
analysed path; plain `-O` therefore appears to combine three `lrand48` bytes
with three uninitialised stack bytes. It is not a trustworthy factory-MAC
source and should not be ported. `PSConfig_7820_rev26.psr` itself requests a
3,000,000-baud UART with flow control (`01ea`, `01bf`), so loading the PSR and
then continuing at 115200 cannot work: any PS load must be followed by the
reference's reset/re-attach sequence and host-side switch to `B3000000` with
`CRTSCTS`. `B3000000` is defined in the CM13 bionic headers. `bccmd` also
contains a separate `bdaddr` command referencing `/efs/bluetooth/bt_addr`;
that is not used by `psload` and is out of scope.

### 3. Proposed Bluetooth work (awaiting approval; no code written)

The least invasive path that avoids the absent BlueZ libraries is to add a
bounded CSR BCCMD PS loader inside the existing `libbt-vendor` BCSP code
rather than packaging `bccmd`:

1. **PS load path:** after rfkill power-on and before the Bluedroid HCI bridge
   is exposed, establish BCSP at 115200, request RAM PS load from
   `/system/etc/PSConfig_7820_rev26.psr` with bounded per-command timeouts and
   response/status checks, issue the warm reset, then switch `ttyHS0` to
   `B3000000` with `CRTSCTS` and re-establish BCSP before returning the HCI
   socket. Only controller RAM is to be written; no PSROM/NV/flash command,
   no hardcoded BD address, and no persistent PS write. On timeout or bad
   response, log the exact stage and fail the bring-up rather than claiming
   `FW_CFG` success. The PSR is bundled as a plain `/system/etc` data file
   (SHA-256 `783b4bac...` verified against the CM11 reference).
2. **BD_ADDR path:** first diagnose the empty `btmac` file by adding minimal
   logging around the oncrpc NV read/validation (or a read-only diagnostic
   run) and keep the existing NV-derived path if it succeeds. If NV is invalid
   or unavailable, do not hardcode or flash an address; ask for a separate
   decision on a temporary controller-only/RAM address. The stored
   `bt_vendor_local_bdaddr` must not be blindly assumed to be factory data.
3. **Packaging and test:** changes stay in `/system/lib/libbt-vendor.so`,
   `/system/etc/PSConfig_7820_rev26.psr` and (if needed) `/system/bin/btmac`;
   no boot image or init.rc edit, so no ramdisk risk. The install ZIP is
   paired with a rollback ZIP restoring the current `libbt-vendor.so`
   (SHA-256 `e966c250...`) and removing the added PSR/any changed binary.
   Physical validation requires enabling Bluetooth, checking `dmesg`/`logcat`
   for BCCMD status and `BCSP link established`, then discovery and pairing
   with a real peer, and observing `bluesleep`/`msm_serial_hs_dma` wake locks
   and CPU with Bluetooth on/off. A successful source build alone is not a
   fix; PS/RF and sleep outcome remains **TEST EDİLMEDİ** until then.

| Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- |
| EGL guard error path publishes uninitialized buffer pointer on dequeue failure → guard publishes only successful dequeues and leaves the eglsub slot NULL | **SADECE KAYNAKTA**; device result **TEST EDİLMEDİ** | Patch + audit above; `eglsub-full.dis`, `logcat-all-boot.txt`, `tombstones-summary.txt` | Revert patch and rebuild `libgui`; no device change yet |
| Fatal dequeue trigger: 3-buffer queue with two slots already `DEQUEUED` → third dequeue rejected with `INVALID_OPERATION`/`-ENOSYS`; guard prevents SIGSEGV but not slot starvation | **DOĞRULANDI** for immediate trigger; leaked-slot origin **TEST EDİLMEDİ** | `BufferQueueProducer.cpp:155-205`, `BufferQueueCore.cpp:142-180`, `Layer.cpp:139-146`, logcat `23:54:16.822`–`23:54:18.663` | Not applicable (read-only analysis) |
| `libgui.so` Docker validation: original `c58686ea...` → patched `libgui.so` built from bind-mounted `Surface.cpp.new`, packaged with rollback ZIP | **TEST EDİLMEDİ** (commands prepared, not run) | `/tmp/opencode/egl-fix/{Surface.cpp.new,Surface.cpp.orig}`; build output hash to be recorded | TWRP rollback restores backed-up original `libgui.so`; `/srv` source untouched |
| BT controller init: no PS load/115200 BCSP → minimal RAM-only BCCMD PS load + warm reset + 3 Mbaud/CRTSCTS in `libbt-vendor`, PSR as `/system/etc` data | **SADECE KAYNAKTA** (proposal, not implemented); physical result **TEST EDİLMEDİ** | CM11 reference files in `/tmp/opencode/bt-ref/`; `bt_hardware.c`, `bt_vendor_qcom.c`; `PSConfig_7820_rev26.psr` hash `783b4bac...` | TWRP rollback restores original `libbt-vendor.so` (`e966c250...`) and removes PSR; rfkill power cycle clears controller RAM; no NV/flash write |
| BT address: empty `/data/misc/bluedroid/bdaddr` and CSR default config → diagnose `btmac` NV read, then use valid NV-derived address; fallback requires separate approval | **TEST EDİLMEDİ** (cause of empty file unknown; no address written) | `btmac/btmac.c`, `bt-files.txt`, `dumpsys-bt.txt` | Restore original `btmac`/config if changed; no NV/EFS write made |
| `bccmd` direct reuse: CM11 binary needs absent BlueZ `libbluetooth.so`/`libbluetoothd.so` → rejected in favour of in-library bounded BCCMD PS load | **DOĞRULANDI** (missing libs) / **SADECE KAYNAKTA** (chosen alternative) | `readelf -d bt-ref/bccmd`; `find` over `/srv` vendor/out; `PORTING_NOTES.md:99-101` | Do not install BlueZ blobs; no rollback needed for rejected option |

## 2026-12-18 follow-up 2: libgui artifact, mobile-data check, Bluetooth prep

No reboot, flash, `/system` write, NV/PS write or kernel change was done by
the agent. Device checks were read-only. `/srv/android/cm13` was read only;
the user ran the approved Docker build with the bind-mount.

### 1. `libgui.so` build result and stale-artifact risk

The user ran the prepared Docker command. The build succeeded and replaced
`out/target/product/kylessopen/system/lib/libgui.so` with the patched library
(SHA-256 `4a3d921651d1e3448af983134ee53f8b0f125f2f03bd84b878ab89a3b01bc1d1`,
size 366,440 bytes) while `/srv/android/cm13/frameworks/native/libs/gui/Surface.cpp`
remained unmodified (SHA-256 of the file-backed source unchanged; mtime
`2026-12-14 01:56:25`). The backed-up original is `c58686ea532ac0ff682e6941f887db1f44270e023334bb2252144a3221be065d`
(366,440 bytes). The new library contains the guard strings
`dequeueBuffer_DEPRECATED: dequeueBuffer failed: %d buf=%p` and the fence
messages, and the host-side `git apply --check` for the guard patch against
the current `/srv` `Surface.cpp` succeeds. **Label: DOĞRULANDI** for the build
artifact and hash; on-device behavior remains **TEST EDİLMEDİ**.

**Stale-artifact risk (documented).** `Surface.o` and `libgui.so` in `out/`
are newer than the unpatched `/srv` `Surface.cpp`. A normal build without the
bind-mount will treat the source as up to date and can reuse the patched
`Surface.o`/`libgui.so` even though the source tree is unpatched; conversely,
a clean build, a touched/unpatched `Surface.cpp`, or `m` after deleting the
object will silently produce an unpatched `libgui.so`. The source tree and
the built artifact are therefore out of sync until the patch is permanently
applied and the object is force-rebuilt.

**Permanent apply after device testing (user-run; not done here):**

1. Repo: `/srv/android/cm13/frameworks/native` (its working tree currently
   also has uncommitted `Surface.cpp` and `HWComposer.cpp` edits; keep them,
   do not commit them as part of this patch).
2. From that repo run:
   `git apply --check /home/nothingnessn/kylessopen-cm13/device/samsung/kylessopen/patches/frameworks-native-surface-deprecated-dequeue-error-guard.patch`
   and then `git apply` with the same path. The patch is incremental on the
   current `/srv` `Surface.cpp`; if the file changed, re-check before applying.
3. Force the affected object to rebuild:
   `rm -f /srv/android/cm13/out/target/product/kylessopen/obj/SHARED_LIBRARIES/libgui_intermediates/Surface.o`
   (or remove `libgui_intermediates`), then run the normal Docker command
   `mmm frameworks/native/libs/gui -j2` **without** the bind-mount. Make will
   recompile `Surface.o` and relink `libgui.so` from the now-patched source.
4. Verify the rebuilt `libgui.so` hash is again
   `4a3d9216...` (or compare the source diff and `strings` for the guard);
   record the hash. Do not leave the bind-mount command as the only way the
   patch is present.

**Prepared TWRP ZIPs** under `/tmp/opencode/egl-fix/artifacts/`:

| Package | SHA-256 | Payload verification | Script verification | Label |
| --- | --- | --- | --- | --- |
| `kylessopen-libgui-install.zip` | `6c7ff2e0f6b48c69e8463a031c356f49388d19bc7bcf9c52657d24ad14cfa1d4` | `libgui.so` = `4a3d9216...` (patched), 366,440 bytes, ZIP test clean | First line `ui_print("NothingnessN");`; device assert `kylessopen`; mounts `/system` ext4 `mmcblk0p16`; only `package_extract_file("libgui.so", "/system/lib/libgui.so")`; `set_metadata` uid 0 gid 0 mode 0644 selabel `u:object_r:system_file:s0`; unmounts; no `/data` mount, no delete/wipe/format/run_program | **DOĞRULANDI** (static ZIP/script audit); flash **TEST EDİLMEDİ** |
| `kylessopen-libgui-rollback.zip` | `c597d652cd18f62a08261841581090bc946c81867eddeda0eb032850976deadd` | `libgui.so` = `c58686ea...` (exact original backup), 366,440 bytes | Same single-target script/metadata as install but with original payload | **DOĞRULANDI** (static ZIP/script audit); flash **TEST EDİLMEDİ** |

Both ZIPs use the same `update-binary` already verified in the APN package
(SHA-256 `da4f75db...`, 615,108 bytes). The install script does not touch
`/data` or any other file; the rollback restores the exact original library.

### 2. Mobile data after APN package installation

The user reported installing `kylessopen-apn-data-install.zip` and that mobile
data now works. Read-only checks confirm the installed `/system/etc/apns-conf.xml`
on the device has SHA-256 `65575957...`, identical to the patched
`apns-conf.fixed.xml` (the original was `4f85c0f9...`). Radio logs from the
01:07 session show the rebuilt telephony database selecting `Vodafone Live`
(`vflive`, APN id 1095) with empty proxy/port fields, `authtype=3`,
`protocol=IP`, `roaming_protocol=IP`, and a successful `SETUP_DATA_CALL` with
`status=0`, `active=2`, `ifname=rmnet0`, an IPv4 address, gateway and DNS
servers present; `DCT` logged `onDataSetupComplete: success apn=vflive` and
ConnectivityService registered `MOBILE[EDGE] ... CONNECTED`. Note that the
selected default APN in the captured logs was the fixed `vflive` entry, not
the `internet` entry. At 01:09:55 the data call was torn down with
`reason=specificDisabled`; at 02:14 the read-only check showed
`settings get global mobile_data` = `0`, no active default network and
`ping` returning network unreachable. Therefore live ping/validation could not
be repeated while the data switch is off; functional mobile data is confirmed
by the user's working report plus the connected-call/APN evidence above
(**DOĞRULANDI** for installation, APN content, data-call setup and user
report; live re-validation with data enabled **TEST EDİLMEDİ**). If a
validation-status check is wanted later, enable mobile data and rerun
`dumpsys connectivity` / `NetworkMonitor` checks.

### 3. Bluetooth preparation

**(a) Proof experiment skipped and why.** The CM11 device tree at commit
`666fc991` contains prebuilt `bccmd`, `btnvtool`, `PSConfig_7820_rev26.psr`,
and BlueZ libraries `libbluetooth.so` (78,996 bytes), `libbluetoothd.so`
(211,692 bytes), `libbtio.so` (13,760 bytes). It does **not** contain
prebuilt `hciattach`, `hciconfig` or `hcitool`: those are listed as
`PRODUCT_PACKAGES` in `kk_kylessopen.mk` (built from BlueZ source in CM11),
and no copies exist in the local evidence, `/srv` build output, vendor tree
or on the device. In addition, `libbluetoothd.so` and `libbtio.so` require
`libdbus.so` and `libglib.so`, which are absent from both the CM13 device and
`/srv` output. `bccmd` therefore cannot load (`libbluetoothd.so` dependency),
and the reference attach/scan commands have no binaries. The manual proof
experiment was skipped rather than pushing incomplete/risky BlueZ blobs that
would also race Bluedroid for rfkill/`ttyHS0`. **Label: TEST EDİLMEDİ**
(blocked: missing `hciattach`/`hciconfig`/`hcitool`, `libdbus.so`,
`libglib.so`); the PS-missing hypothesis remains unproven until the rebuilt
vendor library is physically tested.

**(b) BD address source check.** On the live CM13 device `/proc/mounts`
contains only `/system`, `/cache` and `/data`; there is no `/efs` or
`/persist` mount, and `/efs`, `/persist`, `/efs/bluetooth` and
`/efs/bluetooth/bt_addr` do not exist as paths (read-only check). The block
devices `/dev/block/mmcblk0p19` and `/dev/block/mmcblk0p11` exist per
`/proc/partitions`; the CM11 `ramdisk/fstab.qcom` maps `mmcblk0p19` to `/efs`
and `mmcblk0p11` to `/persist`, while the CM13 `fstab.kylessopen` in both the
documentation repo and `/srv` has no `efs`/`persist` mount entries. Therefore
`/efs/bluetooth/bt_addr` cannot be read without mounting the partition; its
existence is **TEST EDİLMEDİ** and no address was read or written. The
current `/data/misc/bluedroid/bdaddr` exists but remains the empty file from
the previous read-only check. If the CM11 `/efs/bluetooth/bt_addr` path is to
be used, mounting `/efs` read-only (or reading it in recovery) is a separate
change requiring approval; until then no reliable on-device BD address source
is confirmed and the random/persistent-address fallback remains a separate
decision.

**(c) PSR provenance, size and licensing.** `PSConfig_7820_rev26.psr` was
downloaded unmodified from
`KylessPAC/android_device_samsung_kylessopen`, commit
`666fc991859d2e119d021d88fd8454b8f4e82fcd`, path
`prebuilt/system/etc/PSConfig_7820_rev26.psr`; it is 13,364 bytes, ASCII,
SHA-256 `783b4bac0e63e4d945e486985f81e89cc11cf8679445adccf954c49f32e4b599`,
identical to the earlier `kk-PSConfig.psr` copy. The file has no license
header; its header contains CSR internal tracking text (`$Revision: #4 $`,
built 2012-08-24, depot path) and no explicit redistribution license is
included in the file or the CM11 device tree beyond the public GitHub
repository. Treat it as proprietary controller configuration: **do not commit
it to git**; it is kept only under `/tmp/opencode/bt-fix/artifacts/` and inside
the TWRP install ZIP. **Label: DOĞRULANDI** (provenance/size/hash/content);
license status **SADECE KAYNAKTA** (no explicit license found).

**(d) Implemented source patch (not built or flashed by the agent).**
`device/samsung/kylessopen/libbt-vendor/bt_hardware.c` now adds a bounded
CSR BCCMD path in `libbt-vendor` using the existing BCSP engine:

- Initial link remains at 115200 on `ttyHS0`; the loader parses only active
  `&` lines from `/system/etc/PSConfig_7820_rev26.psr` (77 keys, max 64
  words), writes each key with BCCMD `CSR_VARID_PS` (`0x7003`) and
  `CSR_STORES_PSRAM` (`0x0008`) only, with a 1,500 ms per-key timeout and
  non-zero status rejection. No PSROM/NV/flash store is requested.
- After all keys succeed it sends `CSR_VARID_WARM_RESET` (`0x4002`, 800 ms
  bound), waits 50 ms, reconfigures `ttyHS0` to `B3000000` with `CRTSCTS`
  and even parity (matching CM11 `hciattach ... bcsp 3000000 flow`), and
  re-establishes BCSP before exposing the HCI socket.
- On any failure after the initial 115200 link (missing PSR logs a warning and
  continues; malformed key, timeout, BCCMD status, warm-reset, UART or 3 Mbaud
  BCSP failure), it logs the failing stage, closes the UART, toggles rfkill
  off/on to clear partial controller RAM, reopens at 115200 with the original
  odd-parity/no-flow settings, re-establishes BCSP and continues with
  controller defaults. Only if that recovery link also fails does Bluetooth
  serial open fail. No boot-image or `init.rc` change is made, so the
  boot-loop risk is limited to the Bluetooth process; worst case is Bluetooth
  failing to start until the ZIP is rolled back, not a boot loop. Runtime
  result remains **TEST EDİLMEDİ**.

**Build command to run after backing up the original (user-run):**

```bash
mkdir -p /tmp/opencode/bt-fix/backup
cp -a /srv/android/cm13/out/target/product/kylessopen/system/lib/libbt-vendor.so \
      /tmp/opencode/bt-fix/backup/libbt-vendor.so.orig
sha256sum /tmp/opencode/bt-fix/backup/libbt-vendor.so.orig
```

Expected backup hash: `e966c250a3729d9a867e0308c58f8fe8f9406ac5df2e46d3e69569f51edf7556`.

```bash
docker run --rm \
  -u "$(id -u):$(id -g)" \
  -e HOME=/srv/android/home -e USER=builder \
  -v /srv/android:/srv/android \
  -v /home/nothingnessn/kylessopen-cm13/device/samsung/kylessopen/libbt-vendor/bt_hardware.c:/srv/android/cm13/device/samsung/kylessopen/libbt-vendor/bt_hardware.c:ro \
  -w /srv/android/cm13 \
  cm13build:14.04 bash -lc 'set -e; source build/envsetup.sh && lunch cm_kylessopen-userdebug && mmm device/samsung/kylessopen/libbt-vendor -j2'

sha256sum /srv/android/cm13/out/target/product/kylessopen/system/lib/libbt-vendor.so
```

After the build, either the user or the agent runs
`python3 /tmp/opencode/bt-fix/package_bt_zips.py /srv/android/cm13/out/target/product/kylessopen/system/lib/libbt-vendor.so`
to create the paired install ZIP and refresh the rollback ZIP. The install
ZIP writes only `/system/lib/libbt-vendor.so` and
`/system/etc/PSConfig_7820_rev26.psr` (both 0644 root:root
`u:object_r:system_file:s0`); no `/data` operation. The rollback ZIP restores
original `libbt-vendor.so` (`e966c250...`) at the same metadata and deletes
`/system/etc/PSConfig_7820_rev26.psr`. The rollback ZIP already exists:
`/tmp/opencode/bt-fix/artifacts/kylessopen-libbt-vendor-rollback.zip`, SHA-256
`55e463f4fbc4363a45196e38319e58bf16b4578c0592b1d3216c8e7cf2c49d5d` (payload
hash verified, script audited). The install ZIP is intentionally not created
until the new library exists. The same stale-artifact note as for `libgui`
applies to the bind-mounted build: after testing, permanently apply
`/tmp/opencode/bt-fix/bt_hardware.c.patch` (or copy the committed
`libbt-vendor/bt_hardware.c` from the documentation repo) into
`/srv/android/cm13/device/samsung/kylessopen`, remove
`out/target/product/kylessopen/obj/SHARED_LIBRARIES/libbt-vendor_intermediates`,
and rebuild without the bind-mount; `/srv` device source remains unpatched
until then.

| Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- |
| `libgui` patched out artifact (`4a3d9216...`) with unpatched `/srv` source → force rebuild from permanently applied patch after test; stale-artifact risk documented | **DOĞRULANDI** (artifact hash); permanent-apply steps **SADECE KAYNAKTA**; device test **TEST EDİLMEDİ** | Build output above; `/srv` source mtime; patch `git apply --check`; `egl-fix/artifacts/SHA256SUMS` | Restore `libgui.so.orig` (`c58686ea...`) via rollback ZIP; revert patch and rebuild |
| `libgui` TWRP packages: install writes only `/system/lib/libgui.so` (0644 root:root `system_file`) from `4a3d9216...`; rollback restores exact `c58686ea...` | **DOĞRULANDI** (static ZIP/script audit); flash **TEST EDİLMEDİ** | `kylessopen-libgui-{install,rollback}.zip` hashes above; updater scripts; update-binary `da4f75db...` | Rollback ZIP; no `/data` touch |
| Mobile data: original APN/proxy state → fixed APN installed (`65575957...`), `vflive` proxy cleared, authtype 3; data call connected on rmnet0 at 01:07; user reports working | **DOĞRULANDI** (install/APN/data-call setup/user report); live check **TEST EDİLMEDİ** (mobile_data=0 at 02:14) | Device `apns-conf.xml` hash; radio/main logs 01:07–01:09; user report | `kylessopen-apn-data-rollback.zip` (`65b3048b...`) + reboot |
| BT manual CM11 proof experiment: use `bccmd`/`hciattach`/`hcitool` + BlueZ libs in `/data/local/tmp` to isolate missing PS load → skipped (not run) | **TEST EDİLMEDİ** (blocked) | CM11 tree/kylessopen.mk; local/device/out searches; `readelf -d` on BlueZ libs; missing `libdbus.so`/`libglib.so` | No files pushed or changed; no rollback needed |
| BD address source: `/efs/bluetooth/bt_addr` from CM11 fstab (`mmcblk0p19`) → not mounted on CM13; `/efs` path absent, file existence unknown; no address read/written | **DOĞRULANDI** (not mounted/absent path); file existence **TEST EDİLMEDİ** | `/proc/mounts`, `/proc/partitions`, live `ls` check; CM11 `ramdisk/fstab.qcom`; CM13 `fstab.kylessopen` | No change made; mount/read requires separate approval |
| BT PSR provenance: unmodified CM11 file (13,364 bytes, `783b4bac...`) from commit `666fc991` → kept only in `/tmp/opencode/bt-fix/artifacts` and install ZIP, not committed (no explicit license) | **DOĞRULANDI** (hash/size/source); license **SADECE KAYNAKTA** | `sha256sum`, `cmp` with `kk-PSConfig.psr`, file header; `git ls-files` has no PSR | Remove artifact/install ZIP; no git history contains PSR |
| BT vendor init: 115200-only BCSP, no PS load → bounded BCCMD PSRAM PS load + warm reset + 3 Mbaud/CRTSCTS link, fallback to 115200 defaults on any failure, RFKILL power-cycle clearing partial RAM | **SADECE KAYNAKTA**; build/runtime **TEST EDİLMEDİ** | `device/samsung/kylessopen/libbt-vendor/bt_hardware.c`; `/tmp/opencode/bt-fix/bt_hardware.c.patch`; static syntax check only | Rollback ZIP restores original `libbt-vendor.so` (`e966c250...`) and deletes PSR; rfkill power cycle clears controller RAM; no NV/flash write |

## 2026-12-18: BT build packaged and preliminary libgui device check

The user completed the BT Docker build successfully. The output library is
`e2d10cdf6ba4fd0d43ca8e8eedd3039d84ac1373e33cabf8249223bd7ebb6a77`
(22,096 bytes). Its original backup still matches `e966c250...`. No further
build, reboot, flash or device setting change was performed by the agent.

**Correction to the previous package audit:** the original CM11 PSR includes
an active `PSKEY_BDADDR` (`0x0001`) assignment. The current loader sends every
active assignment, so the earlier claim that the original package contains no
hardcoded address was incorrect. Although the requested store is controller
RAM, applying that entry would violate the user's no-hardcoded-address rule.
Do not use the earlier `kylessopen-libbt-vendor-install.zip` (hash
`1558a6cf...`) or regenerate it with the old temporary packaging script.

The replacement `tools/package-bt-test.py` keeps the user's exact compiled
library unchanged, checks all input hashes, and removes **only** that one
active address assignment from a derived PSR. The original reference at
`/tmp/opencode/bt-fix/artifacts/PSConfig_7820_rev26.psr` is unchanged:
13,364 bytes, `783b4bac...`, from KylessPAC CM11 commit
`666fc991859d2e119d021d88fd8454b8f4e82fcd`. The installed derivative has
76 active assignments, hash
`087c0851d952b0a4124b7ac437b999a128c010a805588c22be3401dff926e2ca`.
This deliberately supersedes the earlier plan to install the reference PSR
byte-for-byte, to preserve the explicit prohibition on hardcoded addresses.
No address value, PSR or binary is committed. All PSR licensing limitations
documented above still apply. No factory address source has been established.

Replacement packages in `/tmp/opencode/bt-fix/artifacts/`:

- `kylessopen-libbt-vendor-install-no-bdaddr.zip`, SHA-256
  `ff9889bd72ce9f7c54e5dad5e5086b6005da8983c997606ae2ad5c7282b81c78`.
  Contains the exact `e2d10cdf...` library and the derived PSR, installed as
  `/system/lib/libbt-vendor.so` and `/system/etc/PSConfig_7820_rev26.psr`.
- `kylessopen-libbt-vendor-rollback-no-bdaddr.zip`, SHA-256
  `707397e679d9ef0f319ee64152ef2edc52e90f477d1c731fbb788e976b73fb92`.
  Restores exact original `e966c250...` and deletes only the added PSR.

Both start with `ui_print("NothingnessN");`, assert the kylessopen device,
require a successful `/system` mount and payload extraction, and set restored
or installed files to 0644 root:root `u:object_r:system_file:s0`. The updater
binary matches `da4f75db...`. ZIP integrity and extracted payload equality
passed. No `/data`, boot image, kernel, EFS or NV operation is in either script.
The agent has not installed these packages. BT discovery/pairing remains
**TEST EDİLMEDİ**; PS loading remains an experimental hypothesis.

Read-only ADB checks at device time 01:45 (uptime about 18 minutes) found
installed `libgui.so` hash `4a3d9216...`, matching the guard build, and installed
BT library `e966c250...`, still the original. This distinguishes the separate
libgui and BT ZIPs despite the package-path mix-up in the user's description.
The retained crash buffer was empty and retained main/system logs contained
none of the target dequeue/unknown-buffer/EGL_BAD_ALLOC messages. The only
matched BT initialization entry was `BCSP link established` at 01:28:31.
Combined with the user's report that the previously crashing Settings action
survived a short test, the EGL result is **GEÇİCİ DOĞRULANDI**. There is no
evidence that the failing dequeue path was exercised during this test, so it
does not prove recovery under buffer starvation or sustained stability.
No automated UI stress, force-stop, buffer clearing or setting changes ran.

| Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- |
| BT build pending → user's build succeeds, exact `e2d10cdf...` library packaged | **DOĞRULANDI** (build/payload); discovery **TEST EDİLMEDİ** | User build output, host SHA-256, ZIP payload equality | Replacement rollback restores original `e966c250...` and removes PSR |
| Original PSR includes a fixed address assignment → derivative excludes only PSKEY_BDADDR, 76 active keys remain | **DOĞRULANDI** (package audit); runtime **TEST EDİLMEDİ** | `tools/package-bt-test.py`, input/derivative hashes, `SHA256SUMS-no-bdaddr` | Keep original reference locally; use rollback for the device |
| Settings previously crashed → user reports no crash at the same point in a short test; target errors absent from retained logs | **GEÇİCİ DOĞRULANDI** | Installed libgui hash `4a3d9216...`; read-only logcat at 01:45; user report | Separate libgui rollback restores `c58686ea...` |

## 2026-12-18: Bluetooth enable regression diagnosed; v2 source prepared

The user installed the no-BDADDR test package and reported that Bluetooth
would no longer enable. Read-only ADB checks confirm installed library
`e2d10cdf...`, installed PSR `087c0851...`, and correct 0644 root:root
system_file metadata. Raw logs and pulled files remain outside git under
`~/ky-evidence/bt-regression-20261218/`; no address is reproduced here.
No device toggle, flash, reboot or target build was performed by the agent.

The same sequence occurs on multiple recorded attempts. Device-time example:

| Time | Evidence | Interpretation |
| --- | --- | --- |
| 02:15:10.249 | `bt_hci: start_up` | Bluedroid starts its 8 s startup timer |
| 02:15:11.081 | `ky_bcsp: BCSP link established` | Initial 115200 link works |
| 02:15:17.994 | `PS load: 76 keys written to controller RAM` | Loader reports completion after 6.913 s; old reply checks were incomplete |
| 02:15:18.254 | `bt_hci: startup_timer_expired` | 8 s startup budget expires during reattach |
| 02:15:21.220 | `PS load: BCSP link at 3 Mbaud failed` | Requested fast transport does not establish; underlying cause still unknown |
| 02:15:22.256 | `Error enabling Bluetooth (enable timeout)` | Adapter gives up |
| 02:15:22.301 | `BCSP link established (defaults)` | Fallback works about 45 ms too late for the adapter and 4 s after the HCI timer |

`system/bt/hci/src/hci_layer.c` defines `DEFAULT_STARTUP_TIMEOUT_MS=8000`
and arms the timer before USERIAL_OPEN. The new PS transaction loop slept
1 ms even when `ubcsp_poll()` returned zero. The BCSP implementation emits
one TX byte per immediate poll: this introduced per-byte delay across every
PS packet. The 4000-iteration link loop also counted immediate TX work
instead of enforcing an elapsed-time budget. Its late successful fallback
could not undo Android's already-expired startup. These are source and
runtime evidence for the enable regression, not proof that PS omission was
the original discovery problem. SELinux reports permissive mode, so the
retained AVC messages do not establish an enforcing denial as the cause.

**v2 changes (source only; target build/test pending):**

- Honor immediate BCSP polling without sleeping per byte. Sleep only when
  BCSP requests a delay and no received input is buffered.
- Use monotonic elapsed deadlines: 600 ms per link, 350 ms per PS command,
  2000 ms for the entire PS load, 400 ms for reset and 5500 ms shared serial
  initialization budget. UART EAGAIN polls honor the remaining shared
  budget. These bound userspace loops; kernel syscall/scheduler delays are
  not a hard realtime guarantee and require device measurement.
- Keep 115200/no-flow through warm reset; omit PSKEY_UART_BITRATE (`0x01ea`)
  and PSKEY_UART_FLOW_CONTROL (`0x01bf`) from this test profile. The loader
  itself skips those keys and PSKEY_BDADDR (`0x0001`) even if provided an
  unfiltered file. The known CM13 odd-parity setting is tried first; an
  even-parity reattach at the same baud is a bounded fallback. RF/other PS
  entries remain experimental. The 3 Mbaud failure is deferred, not claimed
  fixed. If PS loading/reattach fails, rfkill recovery still attempts the
  original 115200 defaults before returning serial-open failure.
- Validate BCCMD response channel, event length, response command, word
  count, sequence, varid and status. Remember a response received before the
  reliable transmit ACK and keep pumping until both arrive, preserving
  stack-backed command lifetime until ACK. Log nonzero status with its key.

The derivative PSR now has 74 active assignments, SHA-256
`0f1c4f89f29b8720706ae0720fe2e150deaf38bc00ef3d064f6666f36c1bfeb0`.
Only the three protected assignment lines differ from the unchanged CM11
reference `783b4bac...`. Original provenance/licensing restrictions remain;
PSR and binaries stay outside git. No factory/random address is provisioned.

Host tests in `tools/tests/bt-ps-loader.c`, with ASan/UBSan and warnings as
errors, passed 74 PSRAM writes, protected-key filtering, immediate polling,
response-before-ACK, rejection of wrong sequence/varid/channel/length,
nonzero status handling, silent-command/link deadlines, empty values and
blocked UART output. These use a simulated controller and do not measure
real UART/RF performance or establish that Bluetooth will enable. Shell
syntax validation and a read-only `git apply --check` against `/srv` passed.

**Next user-run command (build and package, no device operation):**

```bash
bash /home/nothingnessn/kylessopen-cm13/tools/build-bt-test-v2.sh
```

This checks the existing original backup `e966c250...` without overwriting
it, snapshots the patched source, mounts `/srv/android` read-only and only
`out/` writable in Docker, and bind-mounts the source snapshot. It builds
only libbt-vendor, prints the resulting SHA-256 and invokes the packager
with that expected hash. The packager rejects an older library lacking the
v2 marker. Both final install/rollback scripts keep the established two
/system targets and metadata; no /data, boot image or kernel operation.

Expected install output after that command:
`/tmp/opencode/bt-fix/artifacts/kylessopen-libbt-vendor-v2-115200-install.zip`.
It does not exist until the user builds v2; do not reuse either earlier
install ZIP. A verified rollback is already available as
`kylessopen-libbt-vendor-v2-115200-rollback.zip` (SHA-256
`707397e679d9ef0f319ee64152ef2edc52e90f477d1c731fbb788e976b73fb92`),
restoring original `e966c250...` and deleting only the PSR. The earlier
no-BDADDR rollback has identical contents and hash. The source/artifact
staleness caveat remains: `/srv` source is unchanged until the user
permanently applies the reviewed patch after testing. The new incremental
patch is `/tmp/opencode/bt-fix/v2/bt_hardware.c.patch`.

| Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- |
| BT enabled without discovery → experimental PS package prevents enable because startup expires before fallback | **DOĞRULANDI** (regression sequence); 3 Mbaud failure cause unresolved | User report, installed hashes, repeated log timelines, 8 s source timer | Existing no-BDADDR or v2 rollback restores `e966c250...` and deletes PSR |
| Per-byte sleeps and late fallback → immediate polling, shared deadlines, 115200-only PS profile and stricter reply matching | **SADECE KAYNAKTA**; physical enable/discovery **TEST EDİLMEDİ** | Source diff; host simulated-controller tests with ASan/UBSan pass | Same original-library rollback; no persistent controller write |
| Earlier ZIP generation accepts only old fixed build → v2 user build script verifies backup and packages only new ARM32 marker/hash | **DOĞRULANDI** (script/static/package checks); Docker build **TEST EDİLMEDİ** | Shell syntax, rollback integrity, packager rejection of old e2d10cdf artifact | Retain original backup; install artifact generated only after user build |

## 2026-12-18: v2 enables Bluetooth through fallback; discovery still empty

The user built and installed v2: library SHA-256
`a4e86d849cce2c7696dbd29519f864ea266aff52881a3115ecd108882bc481ff`,
install ZIP `f5cbae7d...`, PSR `0f1c4f89...`. Read-only ADB independently
confirmed the installed library and PSR hashes. The user reports the nearby
headset and other phone remain undiscovered. No build, toggle, scan, flash,
reboot, setting change or address operation was performed by the agent.

The current boot's log gives a more specific result than "PS loading fixed":

- 02:28:57.285: initial BCSP link established.
- 02:28:57.636: first PS key `0x0017` times out after 352 ms; loader aborts
  after **zero confirmed keys**, then powers the controller off/on.
- 02:28:58.708: default link established, serial ready after 1577 ms.
- 02:29:02.019: adapter reaches ON (state 12).

Thus v2 fixes the observed enable regression on this boot via the bounded
fallback; it does **not** establish that the PS configuration was applied or
that its 115200 post-reset path works. Whether the initial PS timeout is
caused by no wire reply, ACK behavior or the stricter response matching is
unknown: v2 did not log rejected response headers. The earlier mocked host
tests validate programmed invariants, not the CSR controller's real response
layout. Do not infer that PS omission is ruled out as the discovery cause.

`dumpsys bluetooth_manager` includes a base64/zlib CM13 version-1
`BTSNOOP_LOG_SUMMARY` even with file snooping disabled. We decoded the
already-captured dump locally without enabling logging or restarting BT.
CM13's dump routine consumes its memory ring while compressing it; retain
the private dump for replay rather than repeatedly dumping. Source reference:
`btif_debug_btsnoop.c` and `btif_debug_btsnoop.h`. Though the delta field is
named `_ms`, `btif_debug_ts()` actually returns microseconds.

The capture contains five HCI Inquiry (`0x0401`) commands, each accepted with
Command Status `0x00`, followed about 12.79–12.80 s later by Inquiry Complete
`0x00`. There are **zero** Inquiry Result (`0x02`), Inquiry Result with RSSI
(`0x22`) or Extended Inquiry Result (`0x2f`) events in that capture. Therefore
discovery commands reach the controller and complete; the captured host-side
HCI stream has no device results to display. This does not prove that the RF
receiver works or that peers were discoverable during those exact intervals.

A separate initialization anomaly is confirmed: HCI Set Event Mask (`0x0c01`)
returns `0x12` (Invalid HCI Command Parameters). The requested mask includes
the Inquiry Complete and Inquiry Result bits. This is an unresolved
compatibility lead; no causal claim or mask rewrite is made in this step.

Private artifacts are in `~/ky-evidence/bt-v2-discovery-20261218/`.
`tools/bt-hci-summary.py` decodes a saved dump and emits only whitelisted
command/event metadata, status and counts. It never prints names, addresses,
link keys or raw payloads. Its metadata/redaction and malformed-input checks
passed on host fixtures; the real capture decodes to 5 inquiries, 5 completes,
58 Command Completes, 7 Command Status events and no result events.

**v3 diagnostic source prepared, not a claimed discovery fix.**
`bt_hardware.c` now logs at most three reply headers per BCCMD transaction,
including channel, byte/word lengths, response type, sequence, varid, status
and ACK state, plus a timeout summary. Only fixed header fields are logged;
no PS values or address bytes. Existing strict validation, protected-key
filtering, 115200 behavior, time budgets and recovery are unchanged. Discovery
control logs report Inquiry acceptance/completion/result counts and Set Event
Mask status without device identities. The inaccurate bridge comment saying
all CSR vendor commands use channel 2 was corrected: this loader uses the
BlueZ-style HCI `0xfc00/C2` tunnel over channel 5.

ASan/UBSan host protocol/deadline regression tests still pass. Shell syntax
checks pass, and the packager rejects v2 even when its expected hash matches.
No target build ran. The next user-run command is:

```bash
bash /home/nothingnessn/kylessopen-cm13/tools/build-bt-test-v3.sh
```

It reuses the read-only-source/out-writable Docker helper and packages only a
library containing the v3 diagnostic marker. After the user build, output is
`~/kylessopen-artifacts/bt-fix/artifacts/kylessopen-libbt-vendor-v3-diagnostic-install.zip`.
The v3 PS profile is a separate 76-key derivative created by removing only the
BDADDR assignment; the v2 74-key profile `0f1c4f89...` is not reused. The v3
rollback is already available at the same directory as
`kylessopen-libbt-vendor-v3-diagnostic-rollback.zip`, hash `707397e6...`,
restoring exact original `e966c250...` and deleting PSR. No old original backup
is overwritten, and no /srv source is modified. Once the user installs v3 and
attempts BT enable/discovery, inspect its header diagnostics before changing
wire validation or RF settings. Runtime fix remains **TEST EDİLMEDİ**.

| Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- |
| v1 BT cannot enable → v2 serial ready in 1577 ms and adapter ON through fallback | **DOĞRULANDI** (this boot) | Installed a4e86d84 hash, device log 02:28:57–02:29:02 | Original-library rollback removes PSR |
| PS presumed applied → first key times out; zero confirmed keys, defaults used | **DOĞRULANDI** (loader path); real reply mismatch cause unresolved | `PS load aborted after 0 keys (352 ms)` | No persistent controller writes; rollback restores original library |
| Discovery empty in UI → five accepted/completed HCI inquiries, zero result events | **DOĞRULANDI** (capture); RF/PS root cause **TEST EDİLMEDİ** | Private CM13 HCI memory summary; sanitized metadata decoder | Analysis only, no device change |
| Event-mask setup assumed compatible → controller rejects it with status 0x12 | **DOĞRULANDI** (status); effect on discovery **TEST EDİLMEDİ** | HCI Command Complete opcode 0x0c01 | No mask change made |
| PS timeout lacks protocol context → bounded header/ACK diagnostics in v3 | **SADECE KAYNAKTA**; target build/result **TEST EDİLMEDİ** | bt_hardware.c; ASan/UBSan host tests; v3 build/package helper | Original-library rollback, hash 707397e6... |

## 2026-12-18 persistent artifact recovery and BT v3 handoff

All newly created host artifacts, backups, ZIPs and references are stored under
`~/kylessopen-artifacts/`; `/tmp` is not an artifact location. The old
`/tmp/opencode` paths in earlier dated sections are historical and superseded
by this record. No PSR or binary was added to Git.

| Item | Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- | --- |
| Original `libbt-vendor.so` | Missing temporary backup → recovered from kylessopen `target_files_intermediates` at SHA-256 `e966c250a3729d9a867e0308c58f8fe8f9406ac5df2e46d3e69569f51edf7556` | **DOĞRULANDI** | `~/kylessopen-artifacts/SHA256SUMS.recovered`; `bt-fix/backup/libbt-vendor.so.orig` | BT rollback ZIP restores this exact file and removes the PSR |
| Original `libgui.so` | Missing temporary backup → recovered from the same target-files set at SHA-256 `c58686ea532ac0ff682e6941f887db1f44270e023334bb2252144a3221be065d` | **DOĞRULANDI** | `~/kylessopen-artifacts/SHA256SUMS.recovered`; `libgui/libgui.so.orig` | libgui rollback ZIP restores this exact file |
| APN rollback input | Unpatched CM13 target-files XML → SHA-256 `4f85c0f99b47dedb5637d60d658b2d79c290116b13c3f83d41ef21c2080e34a8` | **DOĞRULANDI** | `~/kylessopen-artifacts/apn/apns-conf.xml.orig` | APN rollback restores original system XML; TelephonyProvider rebuilds its database |
| Phone ZIP copies | Five existing APN/libgui/USB/BT ZIPs → pulled into persistent `phone-zips`; each digest matches the previously recorded ZIP digest | **DOĞRULANDI** | `~/kylessopen-artifacts/phone-zips/` and `rollback-artifacts/SHA256SUMS` | Existing phone packages retained as evidence copies |
| Rollback ZIP set | Four missing ZIPs → BT, APN, libgui and USB accessory rollback ZIPs regenerated with `ui_print("NothingnessN");` | **DOĞRULANDI** (package integrity) | `~/kylessopen-artifacts/rollback-artifacts/SHA256SUMS` | Separate ZIP per change; no device install performed |
| BT reference source | Missing local copy → BlueZ 4.99 `hciattach.c` and `tools/csr.h` restored under `bt-ref/`; CM11 device behavior provenance retained | **GEÇİCİ DOĞRULANDI** | `~/kylessopen-artifacts/bt-ref/{PROVENANCE.md,SHA256SUMS}` | Reference-only; not installed or committed |
| Backup automation | None → `tools/backup-artifacts.sh` archives artifact and evidence roots and writes an archive checksum | **SADECE KAYNAKTA** | `tools/backup-artifacts.sh` | Run after every important ZIP generation |

The APN rollback XML is the unpatched build input; its hash differs from the
patched APN XML inside the phone's install ZIP by design. The phone USB
accessory ZIP includes the verified `update-binary`.

The v3 build script now bind-mounts reviewed source from the persistent artifact
root, checks the original backup and source hashes, and packages a PSR derivative
only after removing exactly one BDADDR assignment; 76 active PS assignments
must remain. The user's single Docker build command is:

```bash
bash "$HOME/kylessopen-cm13/tools/build-bt-test-v3.sh"
```

The build output is newer than `/srv/android/cm13` source while the reviewed
file is bind-mounted. This stale-artifact risk remains until the reviewed source
is applied to a trial source tree and rebuilt normally. No PSROM/NV/flash write
is involved.

For a later bounded trace, log only BCSP frame length, SLIP framing/escape
counts, channel, reliability sequence, ACK and CRC validity; never log payload
bytes. Compare sync/conf, retransmission and ACK handling with BlueZ 4's BCSP
path. If v3 cannot distinguish framing from controller behavior, park Bluetooth
and retain the known ON/default fallback rather than making another loader
change.

The current read-only libgui follow-up found no SIGSEGV in the bounded logcat
window, while `min undequeued buffer count`, failed dequeue and unknown-buffer
messages remain present. Long-term Dropbox/tombstone monitoring is still
required. APN is installed and working per the owner's report. UI latency (HW
vsync, `pan_display`, SurfaceFlinger latency and thread `wchan`), USB mode
selection (tracked in the separate USB conversation), and a USB-disconnected
battery run remain open. No reboot, flash, partition write, encryption action
or reset was performed.

### V3 bind-mount correction

The first invocation failed before Docker started because the bind source still
used the obsolete `bt-fix/v3/bt_hardware.c` path after the persistent layout
was moved to `bt-fix/build/v3/`. The helper now binds the exact regular file
`~/kylessopen-artifacts/bt-fix/build/v3/bt_hardware.c`, checks its reviewed
source hash before Docker, and fails clearly when the source, output directory,
or original backup is absent. No build or device action occurred in the failed
invocation.

### 2026-12-18 pairing crash and classic L2CAP correction

The next physical test changed the symptom: the other phone discovered
`GT-S7560M`, proving that inquiry results now reach the Android stack. Selecting
the phone triggered a native `com.android.bluetooth` crash at 11:22:42.663.
The tombstone records `SIGABRT` with:

```text
system/bt/device/src/controller.c:430:
get_ble_suggested_default_data_length: assertion "ble_supported" failed
```

The backtrace is `l2cu_allocate_lcb` -> `l2c_link_hci_conn_req` ->
`btm_sec_conn_req`. The local CM13 source initialized every new L2CAP control
block by calling the BLE default data length getter, including
`BT_TRANSPORT_BR_EDR` classic connections. The CSR7820 reports no BLE support,
so a classic incoming connection called a BLE-only assertion and killed the
Bluetooth service. The fix moves that getter into the `BT_TRANSPORT_LE` branch;
classic BR/EDR allocation keeps its zero initialized BLE-only field and uses
the existing classic path.

The corrected `bluetooth.default.so` built successfully. Install and rollback
packages are stored under `~/kylessopen-artifacts/bt-stack-fix/artifacts/`.
The original library backup is SHA-256 `0b1a5de7...`; the corrected build is
`81976166e00bdcb7a9ad442e912ecdc5d7760497bd98a11c3c01e5e82666de02`.
The ZIPs have not been installed and no reboot or device write was performed.
Physical pairing and file transfer remain pending after installation.

### 2026-12-18 BT discovery finding and source correction

The read-only discovery capture narrowed the immediate failure. The diagnostic
library established BCSP, sent HCI inquiry successfully (`command status=0x00`),
and received inquiry complete (`status=0x00`), but no inquiry-result event
arrived in three cycles. Its first PS request returned a CSR BCCMD header with
`varid=0x7003`, `status=0x0000`, matching sequence, and response `type=0x0001`.
The loader expected only `type=0x0003`, timed out, and fell back to defaults
after zero keys. The source correction accepts the observed CSR response type
for the PS SET path while retaining channel, header, length, sequence, varid,
acknowledgement, and status checks. The source hash guard was updated for this
reviewed change. A new library build and physical test are required; no device
write, reboot, or flash was performed during capture.

## 2026-12-18 USB mode selection: init gap and measured launcher comparison

The user reports new debugging-connected and USB-charging notifications after
installing the accessory XML, intermittent Settings termination on USB mode
selection, and selections reverting. No debugging toggle, authorization
revocation or cable reconnection was performed during this investigation.

### Crash capture and its limits

`usb-mode-selection-logcat-1380.txt` preserves the all-buffer dump obtained
after the user selected MTP and PTP. The earlier command was `adb logcat -c`;
no continuous logger was actually started. The dump includes older boot/event
records, so it must not be described as a fully clean, continuously recorded
capture. A time-filtered excerpt is `usb-selection-relevant-excerpt.txt`.

At 11:57:22 and 11:57:26, the activity is
`com.android.settings/.deviceinfo.UsbModeChooserActivity`; it finishes with
`app-request`, as its click listener does at lines 129–132. There is no
`FATAL EXCEPTION`, AndroidRuntime stack trace or matching Settings/native
crash at those timestamps. The captured chooser does log buffer starvation,
failed dequeue and `EGL_BAD_ALLOC`; this is evidence of a graphics error,
not proof of a Java null-service crash. Settings PID 2087 survives both
choices. SystemUI is not recorded crashing in that interval.

The Java crash DropBox retains the earlier
`DevelopmentSettings.onClick(DevelopmentSettings.java:2259)` null
`IUsbManager.clearUsbDebuggingKeys()` failure from December 17. Native
DropBox also retains older Settings RenderThread SIGSEGVs at `0xeaffffbe`,
`eglsubAndroid.so+0x2ff3`, `eglFreeSurface+116`, `eglDestroySurface`; those
records precede this selection capture. The existing Surface dequeue
error-path defect and prepared guard are documented above. They are a
plausible separate graphics cause, but the intermittent USB chooser crash
cannot be assigned a source line from this capture. No speculative Settings
null-check patch was added for that unobserved crash.

### USB request chain and prepared source fix

`UsbModeChooserActivity` calls `UsbBackend.setMode()`;
`UsbBackend.java:96–104` requests MTP/PTP and unlocks data. `UsbManager.java:498`
calls the Binder method; `UsbService.java:290–300` enforces `MANAGE_USB` and
forwards the request. Logcat proves both requests reach UsbDeviceManager:

```text
11:57:22.687 Setting USB config to mtp,adb
11:57:23.755 waitForState(mtp,adb) FAILED: got none
11:57:23.755 Failsafe 1: Restoring previous USB functions.
11:57:26.094 Setting USB config to ptp,adb
11:57:27.109 waitForState(ptp,adb) FAILED: got none
11:57:27.109 Failsafe 1: Restoring previous USB functions.
```

`UsbDeviceManager.java:436–456` writes `sys.usb.config` and waits about one
second for matching `sys.usb.state`; lines 545–550 first request `none`,
then the target. Lines 508–511 restore the previous functions on failure.
Init logs show adbd being stopped/restarted and the kernel receiving `adb`
again. The transient target property values were not independently sampled
during selection; their write path is established by source and service
logs. There is no synchronized before/during/after property trace. Earlier
and later snapshots have `sys.usb.config=sys.usb.state=persist.sys.usb.config=adb`.
The final gadget reads `functions=adb`, `enable=1`, `state=CONFIGURED`.

The installed `/init.usb.rc` and `/init.qcom.rc` were captured, rather than
assuming the source matched the handset. With `sys.usb.configfs=0`, platform
init supplies `none`, `adb` and accessory actions, but no MTP/PTP actions.
`init.usb.configfs.rc` has MTP/PTP actions only for `sys.usb.configfs=1`.
The device init had no MTP/PTP or mass-storage actions either. This missing
legacy action explains the timeout at `sys.usb.state=none` and subsequent
ADB fallback. No USB property permission rejection was found. SELinux is
`Permissive`; the many `/dev/pmem` AVC reports are graphics-related and do
not establish a USB configuration denial.

Runtime `/proc/config.gz` reports `CONFIG_USB_G_ANDROID=y`; the non-Samsung
MTP implementation is selected and FunctionFS is disabled. Kernel
`drivers/usb/gadget/android.c:54,70–77` includes mass storage, ADB, MTP and
accessory code; its function table includes MTP/PTP and mass storage. PTP
uses `mtp_bind_config(c, true)` (lines 684–687), not a separate `f_ptp.c`.
Runtime `f_mtp`, `f_ptp` and `f_mass_storage` directories and `/dev/mtp_usb`
exist. The gadget's `functions` attribute lists enabled functions, not every
supported function. `/dev/mtp_usb` is root:mtp 0660, label `mtp_device`,
matching platform `ueventd.rc:83`.

MediaProvider is installed. Its `MtpReceiver.java:46–65` starts MtpService
when configured MTP/PTP is broadcast, and MtpService creates MtpServer.
`frameworks/base/media/jni/android_mtp_MtpServer.cpp:62` opens `/dev/mtp_usb`.
No active MtpService is listed in the final ADB-only state, which is consistent
with the failed function switch; an end-to-end MTP session is still untested.
Vold reports private, emulated and SD-card volumes mounted. The init service
named `mtpd` is a VPN daemon, not this MediaProvider MTP server.

The local device `ramdisk/init.kylessopen.rc` now adds `mtp`, `mtp,adb`,
`ptp`, and `ptp,adb` actions for the legacy gadget. Product IDs are
`18d1:4EE1/4EE2` and `18d1:4EE5/4EE6`; the ADB fallback/default is preserved.
The source diff passes a batch dry run against the read-only server device
file. This is a prepared source change, not a tested USB fix. It needs an
approved boot-image build/install; no build, repack or flash was performed.
The existing device copy rule installs it as `/init.qcom.rc`, imported by
`/init.rc` on this `ro.hardware=qcom` handset. No system-only workaround ZIP
was prepared: replacing a system file does not install these boot ramdisk
property actions. The new actions acknowledge state like existing platform
actions; future tests must check actual enumeration and transfer as well.

Mass-storage triggers are also absent, but were not added: working export
requires a validated LUN assignment and vold unmount/share flow, and internal
storage is emulated. See `device/samsung/kylessopen/patches/USB_LEGACY_VALIDATION.md`
for the proposal, scope and validation/rollback procedure. Because the new
notification exposes a broken mode-selection path, accessory rollback is
recommended to the user while waiting for a tested fix. Its rollback ZIP
removes the feature XML and requires a user reboot; it cannot undo a future
ramdisk change. The current retained rollback artifact is
`/home/nothingnessn/kylessopen-artifacts/rollback-artifacts/kylessopen-usb-accessory-rollback.zip`;
the earlier temporary directory no longer exists. No rollback was installed
by the agent.

### 120 valid launcher frames; no demonstrated USB performance gain

The successful capture used 12 horizontal launcher swipe pairs (350 ms per
swipe), with 1380000-kHz ceiling, ondemand and 0.5/0.5/0.5 animation scales.
Screen ON and keyguard not showing were confirmed before and after. Recent
framestats contain 120 valid rows, all Flags=0. With the same percentile
index rule used for the earlier raw file, median/p90/p99 are
**84.33/94.03/105.53 ms**, versus **84.21/95.04/106.26 ms**. Differences are
+0.12/−1.01/−0.73 ms. The same raw dump reports 984/1020 janky frames
(96.47%) versus the older raw dump's 553/557 (99.28%); these aggregate
counters cover more frames than the 120-row ring. Do not treat them as
matched 120-frame jank ratios or confuse the older raw dump with its slightly
later 560/564 summary.

The current capture begins at uptime 8348.84 s (139.15 min); the older dump
was at 1618.23 s (26.97 min). It is not the requested roughly-20-minute
comparison, and no reboot was authorized to recreate that condition. The
older interaction included QS cycles followed by horizontal launcher swipes;
the current successful capture uses launcher swipes only, after an earlier
launcher restart and idle interval. Earlier zero-frame attempts occurred
with the screen asleep/keyguard showing and are invalid for performance.
The successful capture temporarily set timeout from its then-current
1800000 ms to 300000 ms and restored the observed 1800000 ms afterward.
No animation, governor, I/O or USB setting changed. The close frame-time
numbers do not demonstrate an improvement, and differing uptime, warmup and
workload prevent attributing any difference to the USB feature ZIP.

| Item | Before → after | Label | Evidence file | Rollback |
| --- | --- | --- | --- | --- |
| USB mode requests | ADB → MTP+ADB/PTP+ADB requested, time out at state none → ADB restored | **DOĞRULANDI** (failure) | `usb-mode-selection-logcat-1380.txt`; `usb-selection-relevant-excerpt.txt` | User accessory rollback ZIP and reboot recommended |
| Installed init chain | no legacy MTP/PTP actions → missing actions confirmed on handset; four device actions prepared | **DOĞRULANDI** (gap); **TEST EDİLMEDİ** (fix) | `usb-installed-init-and-media.txt`; `device/samsung/kylessopen/ramdisk/init.kylessopen.rc` | No fix installed; future boot fix requires original boot-image rollback |
| Final USB state | adb/adb default → adb/adb, functions adb, enable 1, CONFIGURED | **DOĞRULANDI** | `usb-mode-after-selection-state.txt` | No runtime USB write made by agent |
| Intermittent chooser crash | user report → chooser closes normally in captured trial; no corresponding fatal stack | **TEST EDİLMEDİ** (cause) | `usb-selection-relevant-excerpt.txt`; `usb-settings-dropbox-crashes.txt`; `usb-native-crash-index.txt` | Accessory rollback recommended; graphics fix separately requires approval |
| MTP prerequisites | kernel functions/node and mounted volumes → prerequisites present; no working MTP session | **GEÇİCİ DOĞRULANDI** (prerequisites); **TEST EDİLMEDİ** (transfer) | `usb-installed-init-and-media.txt`; `usb-mode-after-selection-state.txt` | No transfer attempted |
| USB charging notifications | absent before ZIP → debugging-connected and USB-charging notifications reported by user | **GEÇİCİ DOĞRULANDI** | User observation; `usb-mode-after-selection-state.txt` (USB online, battery Full) | Accessory rollback ZIP removes XML |
| Launcher frame timing | 84.21/95.04/106.26 → 84.33/94.03/105.53 ms, each 120 valid rows; conditions differ | **GEÇİCİ DOĞRULANDI** (measurement); **TEST EDİLMEDİ** (USB benefit) | `usb-postinstall-frame-comparison.json`; `usb-postinstall-launcher-framestats-1380-valid-attempt.txt`; `usb-postinstall-measurement-state.txt` | Temporary screen timeout restored to captured 1800000 ms |
| Jank aggregate | 553/557 (99.28%) → 984/1020 (96.47%); differing workloads and frame counts | **GEÇİCİ DOĞRULANDI** (counters); **TEST EDİLMEDİ** (causal improvement) | Raw gfxinfo files referenced above | No tuning retained |
| Debug toggle / revoke / RSA / cable | deferred → still deferred until mode switching and crash work is resolved and user reconfirms | **TEST EDİLMEDİ** | User-required test gate | No key or debug setting altered |

## 2026-12-18: independent Bluetooth v4 audit and physical-test handoff

This section supersedes the earlier pending-install/discovery statements for
Bluetooth only. Private evidence is under
`~/ky-evidence/bt-v4-review-20261218/`; filenames below are relative to that
directory unless specified. Raw dumps, addresses, passkeys, keys and binaries
remain outside Git. The full external progress history is
`~/ky-evidence/PROGRESS.md`; the current handoff is also retained in
`BT_PROGRESS_2026-12-18.md`.

### Package and installed-file verification

Both packages reside in `~/kylessopen-artifacts/bt-classic-v4/artifacts/`.
Independent ZIP CRC checks and `unzip -t` pass. Each contains exactly the HAL,
updater-script and update-binary. The first script line is
`ui_print("NothingnessN");`; the script asserts kylessopen, mounts the existing
ext4 system partition if necessary, extracts only
`/system/lib/hw/bluetooth.default.so`, and sets root:root, 0644,
`u:object_r:system_file:s0`. It unmounts system and requests a manual reboot;
it does not reboot, delete data, or write boot/EFS/NV/controller PS flash.
The shared update-binary matches `da4f75db55ab60d966bb0748b019d6021ab87adcc0397891dc1c054581044640`.

| Artifact | SHA-256 |
| --- | --- |
| v4 install ZIP | `95d48391a156a6a7af57f14d68289031aef45184a569bbc98a29d006832ffeeb` |
| v4 HAL, 1,510,252 bytes | `150af9cd254a7e04502a5d72901a184f7b84b5e006068a5bc690eccd6f6108c4` |
| Separate pre-v4 rollback ZIP | `d2a36bfcaad2c05416ac776a2eda8be4da3121037efd1fbb6351267cb3b595be` |
| Rollback HAL, 1,510,252 bytes | `81976166e00bdcb7a9ad442e912ecdc5d7760497bd98a11c3c01e5e82666de02` |

The rollback HAL equals the actual pre-v4 device pull in
`../bt-snoop-round-20261218/baseline/bluetooth.default.so` byte for byte.
It intentionally differs from the **current** device: a fresh read-only pull
matches the v4 HAL exactly, independently confirming that v4 is installed.
Evidence: `package-audit.json`, `rollback-unzip-test.txt` and the private pulls.

### Event mask, discovery and SSP

The first `dumpsys bluetooth_manager` retained the current boot's CM13
in-memory snoop. This is actual captured HCI traffic, not an inference from
the UI or a newly enabled full-file startup capture. The retained summary
contains the startup command and reply, nine EIR events, and three complete
SSP exchanges. Do not repeat the dump expecting the same history: CM13 drains
this summary ring. `hci-metadata.json` contains only whitelisted metadata and
relative microsecond timing, with no addresses, passkeys, names or ACL data.

The wire mask changed from `ffffffffffffbf3d` with status `0x12` to
`fffffbff07f8bf1d` with status `0x00`. EIR (`0x2f`) occurs nine times; IO
Capability Request (`0x31`), Response (`0x32`), User Confirmation Request
(`0x33`) and Simple Pairing Complete (`0x36`) each occur three times.
This verifies the immediate compatibility fix and supports the missing-mask
explanation. The controller's retained default mask was not itself read back,
so the proposed default-mask mechanism remains an inference. There is no
remaining reason to bisect rejected mask bits in this round.

The no-input/no-output peer exchange succeeds: Simple Pairing Complete and
Authentication Complete are both `0x00`, followed by encryption success.
QCY is bonded and both Headset and A2DP state machines are Connected in the
service dump, consistent with the owner's successful pairing report.

Two display-yes/no peer exchanges fail. Their User Confirmation Requests are
followed **30.224290 s** and **30.224887 s** later by Simple Pairing Complete
`0x05` and Authentication Complete `0x05`; disconnection reason is `0x35`.
No positive or negative HCI User Confirmation Reply occurs in either interval.
The owner identifies these failed attempts as Redmi pairing. The pairing
dialog launches at 15:31:44 and 15:32:33; logcat and DropBox record a Settings
`BluetoothPairingDialog` input-dispatch ANR at 15:33:08. The ANR's 12.153-s
CPU window assigns Bluetooth 67% and total CPU 95%. This supports a delayed
confirmation/host responsiveness problem, rather than proof of a wrong PIN.
The responsible thread and exact cause of the load are still unproven:
the ANR entry itself says the traces file was missing. This is a newly
identified **Settings ANR**, not a demonstrated new native Bluetooth crash.
The captured crash buffer is empty; that does not prove lifetime crash freedom.

QCY pairing succeeds, so address provisioning is out of scope. No address
generation, write, fallback, EFS/persist mount, or default-address experiment
was performed or proposed for this handoff.

### Audio and power limits

The owner reports no audible QCY music. The retained log shows A2DP starting
and suspending, 41 `UNDERFLOW` messages and 12 `Audio Congestion` messages.
Audio policy exposes an A2DP device; AudioFlinger has a 44.1-kHz PCM16 A2DP
output. At collection time all tracks were inactive and outputs in standby,
so those dumps do not prove the active playback path or explain the silence.
The vendor source deliberately remains at 115200/no-flow; its throughput is
an additional audio bottleneck candidate, not a measured root cause or an
authorization to retry baud/flow changes. No speculative audio patch was made.

The retained log also has a brief SCO establishment followed by
`Audio Connected without any listener` and immediate disconnect. This does
not verify speech routing. The owner cannot currently install a SIM; do not
request a cellular call. HFP service connection is verified, audible SCO in
both directions remains untested, and a later SIM-free test needs a suitable
audio client rather than a raw connect request alone.

A separate USB-connected, media-idle sample lasted 5.085 s: Bluetooth used
2/509 CPU ticks (0.39%), with `hci_thread` accounting for those two ticks.
The active-since/total-time counters for `bluesleep` and
`msm_serial_hs_dma` both increased by about 5.087 s. Another historical
`bluesleep` entry is inactive. Thus low idle CPU does not establish controller
sleep or acceptable battery drain. USB-free sleep and an actual BT-OFF control
remain untested; no kernel or wake-lock control was changed.

| Before → after | Label | Evidence file | Rollback |
| --- | --- | --- | --- |
| Package only reported ready → both ZIPs independently verified; device HAL equals v4 | **DOĞRULANDI** | `package-audit.json`; `rollback-unzip-test.txt`; private HAL pulls | Pre-v4 rollback ZIP `d2a36bfc…`; owner installation/reboot approval required |
| Set Event Mask rejected `0x12` → accepted `0x00`, nine EIR results, SSP events present | **DOĞRULANDI** | `bluetooth-manager.txt`; `hci-metadata.json` | Same pre-v4 rollback; reintroduces discovery limitation |
| QCY pairing untested → successful authentication/encryption and bonded/connected profiles | **DOĞRULANDI** | `hci-metadata.json`; `bluetooth-manager.txt`; owner report | No bond removed by agent |
| Redmi failed without SSP events → SSP reaches confirmation, two failures after 30.225 s without host HCI confirmation reply | **DOĞRULANDI** (capture); **GEÇİCİ DOĞRULANDI** (host-delay explanation) | `hci-metadata.json`; `logcat.txt`; `dropbox-anr.txt` | No new pairing fix installed |
| Music expected over QCY → no audible sound reported; underflow/congestion retained | **GEÇİCİ DOĞRULANDI** (symptom); **TEST EDİLMEDİ** (cause) | `logcat.txt`; `audio.txt`; `media-audio-policy.txt`; `media-audio-flinger.txt` | No audio change made |
| HFP connected → brief SCO link observed, audible uplink/downlink unverified | **TEST EDİLMEDİ** (speech) | `bluetooth-manager.txt`; `logcat.txt` | No audio client or call started by agent |
| Prior pairing CPU load → current idle BT 0.39%, UART/bluesleep still active | **GEÇİCİ DOĞRULANDI** | `idle-before.txt`; `idle-after.txt`; `idle-metadata.json` | No power control changed |

### Read-only /srv audit

No `/srv` file was edited, reverted or built in this session. In
`system/bt` at HEAD `ad7555c9d783be7e360de0edf114f3da8da70b5f`, the complete
tracked diff contains exactly the following two files:

| Live file | Exact repository representation | Result |
| --- | --- | --- |
| `bta/ag/bta_ag_cmd.c` | `system-patches/replay/system-bt.patch` | HEAD plus patch reconstructs every byte; live SHA-256 `36f26e06e0a346549f7d5d850a66284d6d6f51c9b2c1ac1cc377f41ef9256a3e` |
| `stack/l2cap/l2c_utils.c` | `system-patches/0006-kylessopen-classic-l2cap-ble-guard.patch` | HEAD plus patch reconstructs every byte; live SHA-256 `7da2bc1432373ea542fedba0ccf1bc93a2c835f70c866a6cd3c2e676a4c9d05b` |

`device/src/controller.c` (`f96ccdce…`) and
`stack/btm/btm_ble_privacy.c` (`6330605e…`) equal their **Git HEAD** versions;
they have no current live diff. Those hashes are the **pre-v4 inputs**, not
proof that v4 was directly applied to `/srv`. Historical writes cannot be
determined from current content alone. The existing L2CAP change is real;
reversal remains the owner's decision. Nothing was reverted.

Replaying the Bluetooth replay patch, 0006, and 0007 on a private HEAD copy
also exactly reproduces the v4 controller/privacy/L2CAP build inputs. The
build helper now follows that procedure and binds the reviewed HFP file as
well, removing its dependency on a live dirty L2CAP input. Shell/Python syntax
and byte-equality checks pass; **no new target build or ZIP generation ran**.
Evidence: `bt-source-equivalence.json`, `bt-patch-replay.txt` and private
`~/kylessopen-artifacts/bt-classic-v4/audit-from-head/`.

Related project diffs were saved privately under `srv-audit/`:

| Project | Files different from its HEAD | Repository comparison |
| --- | --- | --- |
| `frameworks/base` | `libs/hwui/AssetAtlas.cpp`, `libs/hwui/renderthread/EglManager.cpp`, `packages/SystemUI/src/com/android/systemui/statusbar/phone/PhoneStatusBar.java`, `services/core/java/com/android/server/BluetoothManagerService.java`, `services/core/java/com/android/server/LockSettingsService.java` | All five exactly reconstructed by `frameworks-patches/replay/frameworks-base.patch` |
| `frameworks/native` | `libs/gui/Surface.cpp`, `services/surfaceflinger/DisplayHardware/HWComposer.cpp` | Both exactly reconstructed by `frameworks-patches/replay/frameworks-native.patch`; the additional deprecated-dequeue guard is not part of this live diff |
| `packages/apps/Settings` | `res/xml/tether_prefs.xml`, `src/com/android/settings/TetherSettings.java`; two untracked `res/values{,-tr}/wifi_ap_clients.xml` files | Both tracked diffs exactly reconstructed by `system-patches/replay/packages-settings.patch`; newly created resource files were included in private reconstruction, not changed live |
| `packages/apps/Bluetooth` | None | Clean |
| `kernel/samsung/kylessopen` | `arch/arm/mach-msm/Kconfig`, `arch/arm/mach-msm/acpuclock-7201.c`, `arch/arm/mach-msm/board-kyle.c`, `drivers/net/wireless/ath/ath6kl/htc.c`, `security/selinux/hooks.c` | Board and HTC files exactly reconstructed from focused 0008/0007 hunks; hooks exactly matches the **untracked** 0011 review-only patch; 1380-MHz Kconfig/clock edits are documented protected user changes, **not represented by a committed patch** |
| `device/samsung/kylessopen` | `Android.mk`, `BoardConfig.mk`, `cm.mk`, `device.mk`, `overlay/frameworks/base/core/res/res/values/config.xml`, `proprietary-files.txt`, `ramdisk/fstab.kylessopen`, `ramdisk/init.kylessopen.rc`, `ramdisk/ueventd.kylessopen.rc`, `sepolicy/file_contexts`; additional untracked source directories listed in private status | Full device-tree changes, not a focused BT patch: Android.mk, overlay, fstab, ueventd and file_contexts match repository copies; BoardConfig.mk, cm.mk, device.mk, proprietary-files.txt and init differ. No claim of complete patch equality; unrelated USB/boot/widget and user work left untouched |

These exceptions mean **not every dirty /srv file can be certified as matching
a committed patch**. No unrelated source was staged to hide that distinction.
Detailed per-file results: `related-source-equivalence.json`,
`kernel-patch-equivalence.json`, and saved project `*.diff.txt`/`*.status.txt`.
Protected hashes remain `melfas_ts.c af0cf045…`,
`acpuclock-7201.c 050dc76c…`, and Kconfig `b5b5b2f5…`, matching
`PORTING_NOTES.md`.

### Next single physical test and bounded iteration

Full-file HCI logging was initially off (secure setting `null`, no file).
After preserving the memory summary, the agent enabled only the HCI snoop
switch through Development Settings. It now reads `1`; the readable
`/sdcard/btsnoop_hci.log` starts with a valid 16-byte btsnoop v1/H4 header.
No `adb root`, Bluetooth off/on, reboot, flash or address operation occurred.
Bluetooth Settings was reopened. Evidence: `snoop-enabled-state.txt`,
`v4-live-start.btsnoop`, saved private UI dumps. The pairing/idle measurements
above precede this UI interaction and full-file logging.

Next ask the owner for **one QCY music playback of 30 seconds**, then collect
the full file, fresh audio/profile snapshots and bounded CPU/thread data.
Restore logging through its switch and restore the original `null` secure
setting after the capture; do not toggle Bluetooth merely to stop logging.
HFP/SCO and Redmi are subsequent, separate physical steps, not a bundled call
or pairing request now. Do not remove the successful QCY bond.

One further corrective iteration remains after v4. Select a single change only
when this capture justifies it, and prepare a hashed install ZIP with a separate
rollback to the currently verified v4 HAL. Device installation/reboot remains
the owner's action. If that one iteration cannot resolve the remaining
Redmi/audio issues, mark those issues **parked**, retaining the working
discovery/QCY baseline and the explicit evidence/open questions. No additional
experimental build, baud change, kernel edit or address provisioning is
authorized by this handoff.

### QCY active-playback capture: confirmed transport capacity mismatch

The owner left music playing and again reported no audible QCY output.
Concurrent profile/audio/HCI snapshots are retained in the private evidence
subdirectory `bt-v4-review-20261218/playback/`. No install, reboot, Bluetooth
restart, kernel change or address operation occurred.

This capture establishes the active host route: AudioPolicy music refCount is
1 on output 14, device `0x80` (A2DP), muteCount 0 and music volume index 15/15.
AudioFlinger's A2DP mixer is not in standby and has one active music track.
The primary output has no active music reference. This rules out “no active
A2DP route” in these snapshots; it does not establish the acoustic output.

The full HCI file has 569,210 bytes and complete record boundaries. Outgoing
ACL reassembly yields **764 complete RTP/SBC media packets**, each with six
99-byte SBC frames: 44.1 kHz, 16 blocks, 8 subbands, joint stereo, bitpool 43.
That encoding needs **272,868.75 bit/s** before RTP/L2CAP/HCI/BCSP overhead.
All 4,584 frames have valid parsed lengths; the private concatenated SBC
decodes with ffmpeg exit 0 and no decoder errors. Decoded PCM has 1,152,137
nonzero samples out of 1,173,504, RMS 8,484 on a signed-16-bit scale. Thus the
captured encoded stream is not digital silence. Neither compressed music nor
decoded samples were added to Git; the private SBC derivative is under
`~/kylessopen-artifacts/bt-classic-v4/playback-analysis/`.

The configured vendor transport remains **115200 baud**, eight data bits with
parity, one start and one stop bit. Even its ideal byte-stream ceiling is
`115200 * 8 / 11 = 83,781.82 bit/s`, before BCSP overhead and acknowledgements.
The captured outgoing HCI ACL rate is only **31,446 bit/s** over the final
60 seconds (772 fragments), and **31,526 bit/s** over the final 30 seconds
(387 fragments). Those windows contain the same respective counts of Number
Of Completed Packets events; this is controller HCI flow-control evidence,
not proof of reception or playback by the headset.

This is a **verified capacity mismatch**: the selected SBC stream cannot be
carried in real time over the configured UART, even if software scheduling
were perfect. It is a strong explanation for sink starvation, but does not
prove it is the only contributor to complete silence. The preceding
underflow/congestion messages belong to the earlier capture; this new retained
log contains no such messages and must not be represented as independently
reproducing them. Bluetooth CPU was 10.76% over 855 ticks in the bounded
playback sample (media_worker 5.15%, hci_thread 3.86%). Full snoop and USB were
active, so these are diagnostic-load figures, not power measurements.

| Before → after | Label | Evidence file | Rollback |
| --- | --- | --- | --- |
| Only idle audio dumps → active A2DP music route, unmuted, volume 15/15, one active track | **DOĞRULANDI** | `playback/audio.txt`, `playback/audio-policy.txt`, `playback/audio-flinger.txt` | No route/volume/effect setting changed |
| Silent encoded input possible → 4,584 SBC frames decode without error to predominantly nonzero PCM | **DOĞRULANDI** | `playback/sbc-metadata.json`, `playback/playback-metadata.json`, `playback/sbc-decode-errors.txt` | Private analysis only |
| UART throughput candidate → SBC needs 272.9 kbit/s versus 83.8 kbit/s ideal UART ceiling and 31.5 kbit/s observed ACL throughput | **DOĞRULANDI** (capacity mismatch); **GEÇİCİ DOĞRULANDI** (explanation of all silence) | `playback/transport-rates.json`, `playback/playback-metadata.json`, `playback/hci-after.btsnoop`; vendor configure_uart source | No transport change installed |
| Playback CPU unknown → Bluetooth 10.76%, no new crash-buffer entries | **GEÇİCİ DOĞRULANDI** | `playback/cpu-before.txt`, `playback/cpu-after.txt`, `playback/crash.txt` | Diagnostic capture only |
| Snoop restoration planned → Settings input attempts did not change secure value 1; logging remains enabled | **DOĞRULANDI** (pending restoration) | `playback/snoop-ui-check.xml`, `playback/snoop-disable-result.txt` | Owner must turn off only the HCI snoop switch; then agent restores original null and verifies the file stops growing |

The UI restoration attempts did not succeed. Do **not** describe snoop as
disabled or the original secure `null` as restored: the observed value remains
`1`. A media-pause command also did not establish playback stopped in the
following snapshot. The next owner action is solely to turn off the named HCI
snoop switch and report completion. No developer master switch, ADB/root
setting, authorization control, service or Bluetooth toggle should be used.

One corrective iteration is still available and has not been consumed by this
capture. Any future audio iteration must address the demonstrated transport
capacity constraint; a routing-only change cannot overcome it. The earlier
failed 3-Mbaud path is historical evidence, not justification to claim a new
baud profile works. After snoop restoration, select and prepare at most one
bounded, RAM-only transport trial with current-vendor rollback, or explicitly
park audio if no justified trial can be prepared within the remaining budget.
Redmi confirmation latency and bidirectional SCO audio remain separate open
issues. Address provisioning remains out of scope because QCY pairing works.

### Snoop restored and final UART-speed trial prepared

The owner turned off the HCI switch. ADB independently read secure
`bluetooth_hci_log=0`, then deleted that entry to restore its saved original
`null` value. Two complete file reads separated by at least five seconds were
identical: **1,052,165 bytes**, SHA-256
`f165b8ef7cf3b3a78d5b1581d55ca68afb931f340ab5d18142134a8d62c96377`.
All 5,861 records parse through the final byte. Bluetooth remains enabled,
state 12. This supersedes the pending-restoration warnings above.
Evidence: private `playback/snoop-restoration.json`, `snoop-restored.txt` and
the two `hci-owner-off*.btsnoop` captures. No `adb root` or BT restart was used.

The remaining single corrective iteration is now a prepared **v5 UART-speed
trial**, not an installed fix. It changes only the transport speed target:
after the existing 74-key 115200 PS startup, it writes `PSKEY_UART_BITRATE`
(`0x01ea`) as two words `000e 1000` (921600) to **PSRAM store 0x0008**,
waits for the checked BCCMD response and reliable ACK, requests a warm reset,
waits 50 ms, and switches the host to `B921600` before BCSP establishment.
The current working parity choice and no-flow-control setting are retained.
Neither the protected PSR address nor UART_CONFIG_BCSP key is imported.
This is distinct from the earlier unsuccessful combined 3-Mbaud/flow profile.

Bitrate encoding follows the local CM11 reference's one `0x01ea` record,
`002d c6c0 = 3000000`; only this non-address record was used for the private
provenance note. Existing kernel source already handles 921600 baud; no
kernel edit is needed. Generic BlueZ CONFIG_UART (`0x6802`) uses a different
format and is **not** the command used by this trial.

If the fast attempt fails, the code performs one existing rfkill recovery to
115200 and reloads the baseline RAM profile without another fast attempt.
The original 5.5-s shared serial deadline still applies. A failed or late
baseline recovery can therefore fail BT enable; fallback is source-tested
logic, not a guarantee that this controller will recover in time. There are
no persistent controller writes or address-provisioning operations.

Source is kept as
`system-patches/0008-csr-uart-921600-ram-trial.patch`, applied only to the
private build copy by `tools/build-bt-transport-v5.sh`. All seven unbound
vendor source/header/makefile inputs matched the reviewed local copies;
the old `/srv` `bt_hardware.c` was replaced only inside Docker by one read-only
file bind. `mmm device/samsung/kylessopen/libbt-vendor -j2` completed in
`cm13build:14.04`. The build log explicitly records a fresh bt_hardware.c
compile, link and strip. No `/srv` source was edited and protected kernel
hashes still match. Only `/srv/.../out` build products were written.

The artifact build copy is SHA-256
`1458359184c4adfab705b03029a086b56f1473bfba31866d5369a78d3776a10c`.
Meaningful ASan/UBSan fault injection verifies the actual generated trial
function's exact PSRAM key/value bytes, successful response-before-ACK with
observed CSR reply type 1, both retained parity choices, rejected status,
reset ACK timeout, silent BCSP link, termios failure and the shared deadline.
The tests mock the hardware; physical baud switching, recovery and audio are
**TEST EDİLMEDİ**. Test source: `tools/tests/bt-uart-trial.c`; private results:
`~/kylessopen-artifacts/bt-transport-v5/build/host-test.txt`.

Artifacts are under `~/kylessopen-artifacts/bt-transport-v5/artifacts/`:

| Artifact | SHA-256 |
| --- | --- |
| `kylessopen-bt-transport-v5-install.zip` | `a7ba2fd9e8c0141c150d5bf813ee23c8efbe6ca8aa63ba2b6e38c838aff2e8e2` |
| Trial `libbt-vendor.so`, 26,192 bytes | `616befb989e121b16d0040a9fc7fb49b250c1b4d3bf7a3a628fd19f7d4a20a3e` |
| `kylessopen-bt-transport-v5-rollback.zip` | `9334868d7863658448c4f4fcfd4eeedf56207ebae9bb69826b9fdfdc80fa7424` |
| Exact current-vendor rollback payload, 26,192 bytes | `beab4278819e0bf271ccf131fe8b45361b4efa87d36cdf084d0ef6e131f3d582` |

Both ZIPs independently pass `unzip -t`, CRC, entry, updater-binary and payload
checks. Both scripts start with `ui_print("NothingnessN");`, assert kylessopen,
mount system, extract **only** `/system/lib/libbt-vendor.so`, set root:root,
0644 and `u:object_r:system_file:s0`, unmount, and request manual reboot.
They do not replace the working v4 `bluetooth.default.so`, alter the PSR,
delete bonds/data, flash boot, or reboot automatically. This v5 rollback is
different from the v4 HAL rollback; use the rollback for the file changed.
Audit and manifests: artifact `AUDIT.json`, `SHA256SUMS`, build `unzip-*.txt`.

Fresh post-build reads confirm the handset still has vendor `beab4278…` and
HAL `150af9cd…`. No ZIP was pushed, installed or flashed, and no reboot was
performed. The build's `out` vendor file is now the uninstalled v5 trial:
do not mistake it for the live source or silently reuse it for a baseline ROM.
The intended source must be rebuilt explicitly before a later full build.

| Before → after | Label | Evidence file | Rollback |
| --- | --- | --- | --- |
| HCI logging remains enabled → switch off verified, original null restored, file unchanged across five seconds | **DOĞRULANDI** | `playback/snoop-restoration.json`; `playback/snoop-restored.txt` | Original state restored; keep raw capture private |
| UART-speed trial absent → private-copy source, sanitizer test and ARM build pass | **SADECE KAYNAKTA** (runtime behavior); **DOĞRULANDI** (build/test) | v5 artifact `build/host-test.txt`, `build/build-v5.log`, `build/SOURCE-SHA256` | Discard only private trial outputs if desired; no live source to revert |
| Original-only rollback inadequate → exact current-vendor rollback prepared and audited | **DOĞRULANDI** | v5 `artifacts/AUDIT.json`, `artifacts/SHA256SUMS`; pre-v5 device pull | v5 rollback ZIP `9334868d…`; restores vendor `beab4278…` while retaining v4 HAL |
| Installed 115200 baseline → unchanged; 921600 operation and audible A2DP remain untested | **TEST EDİLMEDİ** | post-build phone file equality; owner test still required | If BT cannot enable or a new crash occurs after v5, request the v5 vendor rollback; preserve logs first |

Next owner action is the v5 ZIP installation with the required recovery and
Android boots, grouped into this one trial. The agent must not initiate a
reboot or flash. After the owner returns, verify installed hashes and startup
speed/fallback before asking for a separate QCY playback test. If this one
iteration does not resolve the remaining audio/Redmi issues, record them as
parked with the retained evidence; do not start a v6, provision an address or
change the kernel. HFP audible routing remains untested while no suitable
SIM-free client or SIM is available.

## 2026-12-18: legacy USB boot and app-widget package audit

The four legacy MTP/PTP init actions are committed in source (`f38a8ba`), but
their ramdisk is not installed. In the owner's current TWRP session, the widget
install ZIP reported success. The boot install ZIP then failed before its first
boot-partition write; the current boot hash remains the original image. Android
has not rebooted, so neither widget service startup nor USB runtime behavior is
verified. The owner already created a TWRP Boot backup, confirmed in
`/tmp/recovery.log`.

| Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- |
| USB legacy modes had no init actions → four source actions; 12 MiB patched boot package independently checked | **DOĞRULANDI** (package); **SADECE KAYNAKTA** (device runtime) | `device/samsung/kylessopen/patches/USB_LEGACY_VALIDATION.md`; `~/kylessopen-artifacts/usb-boot-20261218/evidence/boot-verification.json` | TWRP Boot backup and guarded boot rollback ZIP |
| No app-widget feature/service → TWRP reported widget ZIP success; runtime awaits reboot | **GEÇİCİ DOĞRULANDI** | Private `/tmp/recovery.log`; feature XML and widget ZIP | Separate widget rollback ZIP deletes the XML |
| Old boot ZIP stopped at renamed BusyBox `awk`; boot hash remains `9a052e64…` → corrected ZIP invokes `/tmp/busybox`, expected image `07cb3689…` | **DOĞRULANDI** (failure diagnosis and read-only hash); corrected package runtime **TEST EDİLMEDİ** | Private recovery log; `~/kylessopen-artifacts/usb-boot-20261218/audit-sandbox-busybox-fix-v2/`; `SHA256SUMS` | Corrected rollback requires patched hash; if unexpected, restore existing TWRP Boot backup |

The corrected boot ZIP hashes, failure diagnosis and detailed script review
are in `USB_LEGACY_VALIDATION.md`. The first ZIP extracted a valid BusyBox but
invoked it as `/tmp/kylessopen-usb-boot-busybox`; this recovery's dispatcher
requires the executable basename `busybox`. It stopped at `awk` before checking
the partition. Read-only TWRP checks after failure show boot hash
`9a052e6406b1ef2f707e56159e99c3975dc5f430b51fefab439501b4d03c6e05` and no
boot-backup directory created by the ZIP. The corrected packager extracts to
`/tmp/busybox`. The new ZIPs pass sandbox install/rollback and abort cases using
regular files only; no real block device was used in sandbox tests. Their
guarded boot and verified-backup behavior is unchanged.

The TWRP Boot backup is already present. The owner should replace the old boot
install and rollback ZIPs on the phone with corrected versions, install the
corrected boot ZIP, then reboot once; the widget ZIP has already reported
success. After the owner reports Android booted, verify appwidget Binder/feature,
physical widget addition, MTP/PTP properties and computer enumeration, and new
application crashes. RSA authorization, revoke-authorizations, and cable-replug
tests remain gated on the owner's later approval after MTP works.

## 2026-12-18: Settings crash watch and display pipeline

The ten-minute `settings-watch-20261218` run recorded eleven libgui reads, all
SHA-256 `4a3d921651d1e3448af983134ee53f8b0f125f2f03bd84b878ab89a3b01bc1d1`.
No tombstone digest appeared after the initial baseline and the streamed log
contained no new non-Bluetooth fatal signature. The first snapshot includes
older cumulative Dropbox records for Settings and Trebuchet RenderThread
SIGSEGVs and an older Browser crash; it also includes Bluetooth SIGABRTs, which
are excluded from this Settings review. These old records are not new crashes
from the watch interval.

The live panel reports `480x800`, three virtual framebuffer pages, MIPI DSI
command-panel type, and a 60.000002 fps SurfaceFlinger configuration. Panel
debugfs reads `vsync_enable=1`, `hw_vsync_mode=1`, notifier period 0, while
SurfaceFlinger reports both framework hardware and software vsync disabled.
Eight synthetic Settings swipes completed after a USB cable replug. The
SurfaceFlinger latency ring had 29 usable timestamps; intervals are noisy and
not a continuous-drawing benchmark. Timed interrupt samples varied from zero in
a quiet five-second interval to 39 MDP / 38 framebuffer updates in another
five-second interaction window. A later eight-swipe sequence produced only
seven MDP/MIPI_DSI/frame-count increments over 13.50 seconds because host ADB
commands were slow. Thread `wchan` snapshots mostly showed `ep_poll` and
`futex_wait`; they do not rule out brief kernel waits.

Source review shows NT35510 Hydis WVGA in DSI video mode with
`frame_rate = 60 /* FIXME */` and an explicit `clk_rate = 499000000`.
`mipi_dsi.c` uses `frame_rate` for clock estimation only when `clk_rate` is
zero, so that fallback is bypassed here; `msm_fb.c` exports the 60 value in
`var->reserved[4]`. The FIXME does not establish a 60-fps software cap or show
that editing the value would improve composition; physical panel timing still
needs measurement. `mdp_dsi_video_update()` waits for MDP DMA completion and
ignores the wait result. This establishes a pipeline-wait candidate, not a
proven root cause. The existing launcher p50/p90 is
84.21/95.04 ms and sampled app threads did not saturate. Current evidence
therefore favors GLES/display-pipeline cost over an application CPU ceiling;
the split among Adreno render cost, MDP/DMA waiting, and physical panel timing
remains **TEST EDİLMEDİ**. A flat continuous-drawing workload was unavailable.

| Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- |
| `TARGET_NO_HW_VSYNC=true`, no HWC → unchanged; runtime still has framework vsync disabled | **DOĞRULANDI** | `BoardConfig.mk`, live SurfaceFlinger/debugfs | No change |
| Slow launcher frames → Settings swipe produced an incomplete/noisy latency ring; no attributable improvement claimed | **GEÇİCİ DOĞRULANDI** | `~/ky-evidence/display-followup-20261218/`; earlier `qs-black-launcher-gfxinfo-1380.txt` | No runtime change |
| Panel timing source `60 /* FIXME */` → unchanged; timing qualification open | **SADECE KAYNAKTA** | `mipi_NT35510_video_hydis_wvga_pt.c:357`; `mdp_dma_dsi_video.c` | No change |

Best next steps by risk/reward: (1) repeat matched scrolling and continuous-draw
SurfaceFlinger/interrupt/wchan capture when ADB remains responsive; (2) qualify
the existing 60 Hz NT35510 timing before changing it; (3) only with explicit
approval, build a `TARGET_NO_HW_VSYNC=false` trial and compare frame pacing,
teardown, suspend/resume, and panel stability. No display-specific kernel or
boot-image change was made or prepared.

### Follow-up playback capture

The owner reopened the audio diagnosis. A new bounded playback capture is
retained privately in `~/ky-evidence/bt-v5-audio-20261218/followup-20261218/live/`.
The log shows A2DP starting successfully, an active track on output `0x80`,
player speed `1.000000`, and 44100 Hz. Between the before/after log snapshots,
**229 additional** `TX queue buffer count 5/4` warnings appear over
16.32 seconds (18:36:28.425–18:36:44.745). The same source path deletes older
queued audio under this condition, so the backpressure/drop mechanism is
reproduced during active A2DP. No UNDERFLOW, Audio Congestion, or fatal-signal
entries appear in this capture. The first TX timer diagnostic reports a large
delta because its static previous timestamp starts at zero; source inspection
shows this is the timer's first invocation and it does not establish a stall.
Across the full active interval, there are 629 queue warnings from
18:36:03.825 to 18:36:44.745 (40.92 seconds); the 229 figure above is the
increment between the two snapshots.

Source review in `device/samsung/kylessopen/libbt-vendor/ubcsp.c:537,802`
finds that the BCSP layer explicitly has a reliable window size of one:
another reliable packet waits for the current packet's ACK. This makes
serial/ACK pacing a plausible source of the downstream backpressure. It is
not proven by these logs: they contain no synchronized BCSP ACK/retry or UART
queue timing, and the runtime 921600-versus-115200 startup branch was not
retained. The established diagnosis remains the A2DP TX queue dropping old
audio under sustained backpressure.

The HCI summary covers a 1,942-second in-memory window and includes 3,609
Number Of Completed Packets events (910 completed ACL packets in its final
10 seconds). Because ACL payloads are omitted, this still cannot establish
RTP continuity or successful remote playout. The new CPU snapshot requested
obsolete PID 2208, absent on the device, so it provides no Bluetooth CPU
measurement. Playback was left paused after capture. No device setting,
service, binary, kernel or address was changed; raw logs and address-bearing
captures remain outside Git.

## 2026-12-18: post-install USB MTP and app-widget verification

The owner installed the corrected USB boot ZIP and widget ZIP, booted Android,
and reports that selecting **File transfer (MTP)** from the USB notification
now actually changes USB mode. This is **DOĞRULANDI (owner-reported device
test)** for the four legacy init actions and is the first functional runtime
confirmation of the ramdisk fix. Computer-side MTP enumeration and file-copy
success remain unconfirmed.

Four later read-only ADB samples observed the regular ADB configuration:
`persist.sys.usb.config=adb`, `sys.usb.config=adb`, `sys.usb.state=adb`,
`/sys/class/android_usb/android0/functions=adb`, `enable=1`, gadget state
`CONFIGURED`, and `sys.usb.configfs=0`. This state was stable across the sample
interval, but it is not an MTP-selected snapshot. MTP persistence after an idle
period, replug, or reboot is therefore **TEST EDİLMEDİ**. No USB property or
gadget attribute was changed by the agent.

App-widget verification is **DOĞRULANDI**: the installed permission XML matches
the packaged source; `pm list features` reports `android.software.app_widgets`;
and `service list` reports the `appwidget` Binder service. Physical addition of
a widget to the launcher remains **TEST EDİLMEDİ**.

The current crash buffer was empty. A bounded recent events-buffer scan found no
non-Bluetooth crash/ANR/fatal events. Dropbox crash-entry timestamp lists match
the pre-install watch exactly; there are no new Settings, Trebuchet, Browser, or
system-server crash records. Android shell access to `/data/tombstones` returns
`Permission denied`, so direct tombstone enumeration could not be completed.
Accessible crash evidence is **GEÇİCİ DOĞRULANDI** as clean; Bluetooth aborts
remain out of scope. Summary-only evidence is kept outside Git under
`~/kylessopen-artifacts/usb-mtp-postinstall-20261218/`.

| Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- |
| MTP trigger path untested → owner selects File transfer and reports real USB mode change | **DOĞRULANDI** (owner-reported) | `USB_LEGACY_VALIDATION.md`; four source triggers in `ramdisk/init.kylessopen.rc` | Corrected boot rollback ZIP `1694424b…`; TWRP Boot backup |
| MTP-selected state unobserved → four live ADB samples show stable ADB-only `config/state/functions`, `enable=1`, `CONFIGURED` | **DOĞRULANDI** (current ADB mode); MTP persistence **TEST EDİLMEDİ** | `usb-readonly-summary.json` | No runtime change |
| Widget feature/service absent → installed XML, PackageManager feature and appwidget Binder service present | **DOĞRULANDI** | `widget-runtime-summary.json` | Widget rollback ZIP `41aa92fc…` |
| Prior Dropbox/crash state → no new accessible non-Bluetooth crash record; direct tombstone list denied | **GEÇİCİ DOĞRULANDI** | `crash-check-summary.json`; prior `settings-watch-20261218` | No crash-related change |
| Long-connected ADB stall not source-attributed → owner reports cable replug recovery; source candidates reviewed, cause unknown | **GEÇİCİ DOĞRULANDI** (symptom report); root cause **TEST EDİLMEDİ** | `android.c`, `msm72k_udc.c`, `UsbDeviceManager.java`, owner report | No change; collect failure-time host/device logs |

### Separate ADB long-connection stall

The owner reports that ADB commands eventually stop responding while the phone
remains connected to the PC and recover after unplug/replug. This is tracked as
a separate intermittent ADB USB-transport/gadget-resume bug, **GEÇİCİ
DOĞRULANDI (owner report)**, not as an MTP init-trigger failure. It did not
recur in the current bounded read-only ADB session, which returned normally.

Source-only review shows `UsbDeviceManager.setUsbConfig()` transitions through
`none` and waits up to one second for `sys.usb.state`; `android_usb` function
changes disconnect/reconfigure/reconnect the gadget. In the UDC driver,
`STS_SLI` marks the link suspended and calls the gadget suspend callback;
`STS_PCI` restores configured state, takes the USB wake lock, and calls resume.
These establish plausible USB function-transition, UDC/PHY suspend-resume, and
stale adbd-transport paths, but do not identify the cause. No failure-time host
trace or correlated device log is available; all root-cause hypotheses remain
**TEST EDİLMEDİ**. Capture host transport state together with device USB/kernel
and adbd logs immediately before and after a future stall. No kernel, service,
property, or boot change was made.
