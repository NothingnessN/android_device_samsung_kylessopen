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
| Animation scale | Original effective window/transition defaults 1.0×; matched A/B/A `am start -W` medians: A1 674 ms → B 758 ms → A2 685 ms. The B run is slower, not a win; retain 0.5× only as the user's visual preference, not as a performance fix | **GEÇİCİ DOĞRULANDI** | `animation-ababa-cycles.txt` |
| Animation frame summary | 1.0× first run: 84/105 janky (80.0%), p90 89 ms; 0.5× run: 84/110 janky (76.4%), p90 85 ms. Small, noisy and not enough to offset the slower B launch median; needs repeat with longer controlled interaction | **GEÇİCİ DOĞRULANDI** | `animation-baseline-settings-gfxinfo.txt`, `animation-half-settings-gfxinfo.txt` |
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
