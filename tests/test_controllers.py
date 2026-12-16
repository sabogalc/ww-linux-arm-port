"""C++ mapping policy + real SDL2 virtual devices. Not physical handheld tests."""
# SPDX-License-Identifier: GPL-3.0-only
import ctypes as C
import ctypes.util
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
GUID='19009b4d4b4800000111000000010000'
LOGGED=GUID+',retrogame_joypad,a:b1,b:b0,back:b8,dpdown:b14,dpleft:b15,dpright:b16,dpup:b13,leftshoulder:b4,leftstick:b11,lefttrigger:b6,leftx:a0,lefty:a1,rightshoulder:b5,rightstick:b12,righttrigger:b7,start:b9,x:b2,y:b3,platform:Linux,'
class GUIDType(C.Structure): _fields_=[('data',C.c_uint8*16)]
class SDLTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        library=ctypes.util.find_library('SDL2-2.0') or ctypes.util.find_library('SDL2')
        if not library: raise unittest.SkipTest('SDL2 runtime unavailable')
        cls.s=C.CDLL(library)
        if not hasattr(cls.s,'SDL_JoystickAttachVirtual'): raise unittest.SkipTest('SDL 2.0.14+ required')
        specs={
            'SDL_Init':([C.c_uint32],C.c_int),'SDL_Quit':([],None),
            'SDL_SetHintWithPriority':([C.c_char_p,C.c_char_p,C.c_int],C.c_int),
            'SDL_JoystickAttachVirtual':([C.c_int,C.c_int,C.c_int,C.c_int],C.c_int),
            'SDL_JoystickGetDeviceGUID':([C.c_int],GUIDType),
            'SDL_JoystickGetGUIDString':([GUIDType,C.c_char_p,C.c_int],None),
            'SDL_GameControllerAddMapping':([C.c_char_p],C.c_int),
            'SDL_GameControllerOpen':([C.c_int],C.c_void_p),
            'SDL_GameControllerClose':([C.c_void_p],None),
            'SDL_GameControllerGetJoystick':([C.c_void_p],C.c_void_p),
            'SDL_GameControllerGetAxis':([C.c_void_p,C.c_int],C.c_int16),
            'SDL_GameControllerGetButton':([C.c_void_p,C.c_int],C.c_uint8),
            'SDL_GameControllerMapping':([C.c_void_p],C.c_void_p),
            'SDL_JoystickSetVirtualAxis':([C.c_void_p,C.c_int,C.c_int16],C.c_int),
            'SDL_JoystickSetVirtualButton':([C.c_void_p,C.c_int,C.c_uint8],C.c_int),
            'SDL_GameControllerUpdate':([],None),'SDL_free':([C.c_void_p],None),
        }
        for key,(args,ret) in specs.items():
            fn=getattr(cls.s,key);fn.argtypes=args;fn.restype=ret
        cls.temp=tempfile.TemporaryDirectory(); d=Path(cls.temp.name)
        (d/'wrapper.cpp').write_text('''#include "controller_mapping.hpp"
#include <cstring>
#include <exception>
extern "C" int plan(const char* m,int n,const char* profile,const char* x,const char* y,char* out,int cap) {
 try { auto p=ww::plan_controller(m,n,{profile,x,y,""});
 if(p.mapping.size()+1>static_cast<unsigned>(cap))return -2;
 std::memcpy(out,p.mapping.c_str(),p.mapping.size()+1);return p.changed?1:0;
 } catch(const std::exception&) {return -1;}}
''')
        subprocess.run(['g++','-std=c++17','-shared','-fPIC','-I'+str(ROOT/'src'),str(d/'wrapper.cpp'),str(ROOT/'src/controller_mapping.cpp'),'-o',str(d/'policy.so')],check=True,capture_output=True)
        cls.policy=C.CDLL(str(d/'policy.so'));cls.policy.plan.argtypes=[C.c_char_p,C.c_int,C.c_char_p,C.c_char_p,C.c_char_p,C.c_char_p,C.c_int];cls.policy.plan.restype=C.c_int
        cls.saved={k:os.environ.get(k) for k in ['SDL_GAMECONTROLLERCONFIG','SDL_GAMECONTROLLERCONFIG_FILE','SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS','SDL_VIDEODRIVER']}
        os.environ.update(SDL_GAMECONTROLLERCONFIG='',SDL_GAMECONTROLLERCONFIG_FILE='',SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS='1',SDL_VIDEODRIVER='dummy')
    @classmethod
    def tearDownClass(cls):
        cls.s.SDL_Quit();cls.temp.cleanup()
        for k,v in cls.saved.items():
            if v is None: os.environ.pop(k,None)
            else: os.environ[k]=v
    def run_device(self,extra='',axes=4,profile='auto',x='auto',y='auto',editable=True,db=False):
        s=self.s
        # Same virtual GUID for the same descriptor across SDL restarts.
        self.assertEqual(s.SDL_Init(0x200),0)
        i=s.SDL_JoystickAttachVirtual(1,axes,17,0)
        b=C.create_string_buffer(33);s.SDL_JoystickGetGUIDString(s.SDL_JoystickGetDeviceGUID(i),b,33);guid=b.value.decode();s.SDL_Quit()
        original=guid+LOGGED[len(GUID):]+extra
        os.environ['SDL_GAMECONTROLLERCONFIG']=original
        with tempfile.TemporaryDirectory() as tmp:
            os.environ['SDL_GAMECONTROLLERCONFIG_FILE']=''
            if db:
                f=Path(tmp)/'db.txt';f.write_text(original+'\n');os.environ['SDL_GAMECONTROLLERCONFIG_FILE']=str(f)
            if editable: self.assertEqual(s.SDL_SetHintWithPriority(b'SDL_GAMECONTROLLERCONFIG',b'',2),1)
            self.assertEqual(s.SDL_Init(0x2000),0)
            try:
                if editable: self.assertGreaterEqual(s.SDL_GameControllerAddMapping(original.encode()),0)
                i=s.SDL_JoystickAttachVirtual(1,axes,17,0);c=s.SDL_GameControllerOpen(i);self.assertTrue(c)
                try:
                    ptr=s.SDL_GameControllerMapping(c);mapping=C.string_at(ptr);s.SDL_free(ptr)
                    out=C.create_string_buffer(8192)
                    status=self.policy.plan(mapping,axes,profile.encode(),x.encode(),y.encode(),out,len(out))
                    self.assertGreaterEqual(status,0)
                    if status: self.assertGreaterEqual(s.SDL_GameControllerAddMapping(out.value),0)
                    j=s.SDL_GameControllerGetJoystick(c)
                    for a,v in enumerate([12000,-15000,26000,-23000,17000,-18000][:axes]):s.SDL_JoystickSetVirtualAxis(j,a,v)
                    s.SDL_JoystickSetVirtualButton(j,12,1);s.SDL_GameControllerUpdate()
                    return tuple(s.SDL_GameControllerGetAxis(c,a) for a in range(4)),s.SDL_GameControllerGetButton(c,8)
                finally:s.SDL_GameControllerClose(c)
            finally:s.SDL_Quit()
    def test_auto_repair_real_sdl(self): self.assertEqual(self.run_device(),((12000,-15000,26000,-23000),1))
    def test_user_priority_would_ignore_api_without_import(self): self.assertEqual(self.run_device(editable=False),((12000,-15000,0,0),1))
    def test_database_and_environment_priority(self): self.assertEqual(self.run_device(db=True),((12000,-15000,26000,-23000),1))
    def test_existing_swapped_axes_retained(self): self.assertEqual(self.run_device(extra='rightx:a3,righty:a2,'),((12000,-15000,-23000,26000),1))
    def test_single_stick_untouched(self): self.assertEqual(self.run_device(axes=2),((12000,-15000,0,0),1))
    def test_ambiguous_six_axes_untouched(self): self.assertEqual(self.run_device(axes=6),((12000,-15000,0,0),1))
    def test_explicit_six_axis_mapping(self): self.assertEqual(self.run_device(axes=6,x='a4',y='a5'),((12000,-15000,17000,-18000),1))
    def test_system_opt_out(self): self.assertEqual(self.run_device(profile='system'),((12000,-15000,0,0),1))
    def test_partial_mapping(self): self.assertEqual(self.run_device(extra='rightx:a2,'),((12000,-15000,26000,-23000),1))
    def test_reconnect_same_policy(self): self.assertEqual(self.run_device(),self.run_device())
if __name__=='__main__':unittest.main()
