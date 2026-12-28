ARCHS = armv6
TARGET = iphone:clang:3.1:3.1

include $(THEOS)/makefiles/common.mk

TWEAK_NAME = SMSFixer
SMSFixer_FILES = Tweak.xm sms_relay.c
SMSFixer_FRAMEWORKS = Foundation UIKit

include $(THEOS)/makefiles/bundle.mk

after-install::
	install.exec "killall -9 MobileSMS || true"
