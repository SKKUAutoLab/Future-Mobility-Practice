"""
-------------------------------------------------------------------
  FILE NAME: Function_Library.py (Simplified Version)
  Copyright: Sungkyunkwan University, Automation Lab.
-------------------------------------------------------------------
  This file contains only the necessary functions for main.py
-------------------------------------------------------------------
"""

import cv2
import numpy as np

"""--------------Computer Vision Variable--------------"""
SATURATION = 150
RED, GREEN, BLUE, YELLOW = (0, 1, 2, 3)
COLOR = ("RED", "GREEN", "BLUE", "YELLOW")
HUE_THRESHOLD = ([4, 176], [40, 80], [110, 130], [20, 40])
"""-----------------------------------------------------"""


class libCAMERA(object):
    def __init__(self):
        self.capnum = 0
        self.row, self.col, self.dim = (0, 0, 0)

    def loop_break(self):
        if cv2.waitKey(10) & 0xFF == ord('q'):
            print("Camera Reading is ended.")
            return True
        else:
            return False

    def hsv_conversion(self, img):
        return cv2.cvtColor(img.copy(), cv2.COLOR_BGR2HSV)

    def gray_conversion(self, img):
        return cv2.cvtColor(img.copy(), cv2.COLOR_BGR2GRAY)

    def initial_setting(self, cam0port=0, cam1port=3, capnum=1):
        # OpenCV Initial Setting
        print("OpenCV Version:", cv2.__version__)
        channel0 = None
        channel1 = None
        self.capnum = capnum

        if capnum == 1:
            channel0 = cv2.VideoCapture(cv2.CAP_DSHOW + cam0port)
            if channel0.isOpened():
                print("Camera Channel0 is enabled!")
        elif capnum == 2:
            channel0 = cv2.VideoCapture(cv2.CAP_DSHOW + cam0port)
            if channel0.isOpened():
                print("Camera Channel0 is enabled!")

            channel1 = cv2.VideoCapture(cv2.CAP_DSHOW + cam1port)
            if channel1.isOpened():
                print("Camera Channel1 is enabled!")

        return channel0, channel1

    def camera_read(self, cap1, cap2=None):
        result, capset = [], [cap1, cap2]

        for idx in range(0, self.capnum):
            ret, frame = capset[idx].read()
            result.extend([ret, frame])

        return result

    def image_show(self, frame0, frame1=None):
        if frame1 is None:
            cv2.imshow('frame0', frame0)
        else:
            cv2.imshow('frame0', frame0)
            cv2.imshow('frame1', frame1)

    def hough_transform(self, img, rho=None, theta=None, threshold=None, mll=None, mlg=None, mode="lineP"):
        if mode == "circle":
            # TODO: 원을 검출하는 OpenCV 함수명을 적으세요
            # TODO: 그래디언트 기반 허프 변환 방법을 나타내는 상수를 적으세요
            return cv2.HoughCircles(img.copy(), cv2.HOUGH_GRADIENT, dp=1, minDist=80,
                                    param1=200, param2=10, minRadius=40, maxRadius=100)

    def color_filtering(self, img, roi=None, print_enable=False):
        self.row, self.col, self.dim = img.shape

        # 1. HSV 변환
        hsv_img = self.hsv_conversion(img)   # hsv_conversion 함수 사용

        # 2. 채널 분리
        h, s, v = cv2.split(hsv_img)

        # 3. 채도 조건
        s_cond = s > SATURATION

        # 4. 색상 조건
        if roi is RED:
            h_cond = (h < HUE_THRESHOLD[roi][0]) | (h > HUE_THRESHOLD[roi][1])   # OR 조건 사용
        else:
            h_cond = (h > HUE_THRESHOLD[roi][0]) & (h < HUE_THRESHOLD[roi][1])   # AND 조건 사용

        # 5. 조건에 맞지 않는 픽셀 제거 -> 밝기값을 0으로 설정
        v[~h_cond], v[~s_cond] = 0, 0

        # 6. 채널 합치기 및 색공간 변환
        # TODO: 수정된 H, S, V를 다시 합치세요
        hsv_image = cv2.merge([h, s, v])

        # TODO: HSV를 다시 BGR로 변환하세요
        result = cv2.cvtColor(hsv_image, cv2.COLOR_HSV2BGR)

        if print_enable:
            self.image_show(result)

        return result

    def object_detection(self, img, sample=0, mode="circle", print_enable=True):
        result = None
        replica = img.copy()

        for color in (RED, YELLOW, GREEN):
            extract = self.color_filtering(img, roi=color, print_enable=True)
            gray = self.gray_conversion(extract)
            circles = self.hough_transform(gray, mode=mode)
            if circles is not None:
                for circle in circles[0]:
                    center, count = (int(circle[0]), int(circle[1])), 0

                    hsv_img = self.hsv_conversion(img)
                    h, s, v = cv2.split(hsv_img)

                    #################################### YOU MUST EDIT ONLY HERE ###############################
                    # 검출된 원이 정말로 해당 색상의 신호등인지 확인하는 검증 과정
                    for res in range(sample):
                        x, y = int(center[1] - sample / 2), int(center[0] - sample / 2)

                        # TODO: 채도가 SATURATION보다 큰 픽셀을 찾으세요
                        s_cond =

                        # RED 색상 처리
                        if color is RED:
                            h_cond = (h[x][y] < HUE_THRESHOLD[color][0])  (h[x][y] > HUE_THRESHOLD[color][1])
                            # TODO: 색상 조건, 채도 조건을 모두 만족하면 count 증가 / 만족하지 않으면 count 그래로 (변화 없음)
                            count += 1 if h_cond and s_cond else count
                        # 다른 색상 처리
                        else:
                            h_cond = (h[x][y] > HUE_THRESHOLD[color][0])  (h[x][y] < HUE_THRESHOLD[color][1])
                            # TODO: 색상 조건, 채도 조건을 모두 만족하면 count 증가 / 만족하지 않으면 count 그래로 (변화 없음)
                            count += 1 if h_cond and s_cond else count

                    # 과반수 원칙 : 샘플의 절반 이상이 조건을 만족해야 인정
                    if count > sample / 2:
                        result = COLOR[color]
                        cv2.circle(replica, center, int(circle[2]), (0, 0, 255), 2)
                    ############################################################################################

        if print_enable:
            if result is not None:
                print("Traffic Light: ", result)
            self.image_show(replica)

        return result