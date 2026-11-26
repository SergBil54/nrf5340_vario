#include "keybord.h"
#include <zephyr/drivers/gpio.h>

#include <stdio.h>
#include <string.h>
#include "../vario_state.h"

void keybord_task(void)
{
	uint8_t now ;
	uint8_t *old;
	uint8_t msg;
	while(1){
		//keybord scan
		for(uint8_t i = 0; i < 3; ++i){
			switch (i){
				case 0://up
					now = gpio_pin_get_dt(&btn_up);
					old = &system_state.keybord.up_btn_state;				
					break;
				case 1://down
					now = gpio_pin_get_dt(&btn_dwn);
					old = &system_state.keybord.down_btn_state;
					break;
				case 2://enter
					now = gpio_pin_get_dt(&btn_enter);
					old = &system_state.keybord.enter_btn_state;
					break;
				default:
					continue;
					break;
			}
//************************************************************************
			if(now > 0){//press_in hold
				*old = *old + 1;
				// if(*old == 2){
				// 	msg = 1+i*5;//emit presset
                //     switch (msg){
                // 		case EVNT_UP_BTN_PRESSED:
                //         	break;
                //     	case EVNT_ENTER_BTN_PRESSED:
	            //             break;
    	        //         case EVNT_DOWN_BTN_PRESSED:
        	    //             break;                    
                //     }
				// }
				if(*old == 33) *old = 161;//go to holded siquence
				if((*old == 161)||(*old == 194)||(*old == 227)){//holded siquence
					if(*old == 227){
						*old = 128;//reset counter
						msg = 4+i*5;//emit holded_1s 
                        switch (msg){
                            case EVNT_UP_BTN_HOLD_1S:
							    system_state.keybord.up_hold_counter++;
                                break;
                            case EVNT_ENTER_BTN_HOLD_1S:
						        system_state.keybord.enter_hold_counter++;
                                break;
                            case EVNT_DOWN_BTN_HOLD_1S:
						        system_state.keybord.down_hold_counter++;
                                break;                    
                        }
					}
					msg = 3+i*5;//emit hold_click
					if(system_state.keybord.settings){
	                    switch (msg){
                    		case EVNT_UP_BTN_HOLD_CLICK:
								if(!(system_state.keybord.settings->up_1s_click_cb || system_state.keybord.settings->up_3s_click_cb))
									if(system_state.keybord.settings->up_click_cb)system_state.keybord.settings->up_click_cb();
		                        break;
    	                	case EVNT_ENTER_BTN_HOLD_CLICK:
								if(!(system_state.keybord.settings->enter_1s_click_cb || system_state.keybord.settings->enter_3s_click_cb))
									if(system_state.keybord.settings->enter_click_cb)system_state.keybord.settings->enter_click_cb();
	                        	break;
	        	                break;
            	        	case EVNT_DOWN_BTN_HOLD_CLICK:
								if(!(system_state.keybord.settings->down_1s_click_cb || system_state.keybord.settings->down_3s_click_cb))
									if(system_state.keybord.settings->down_click_cb)system_state.keybord.settings->down_click_cb();
	                        	break;
                	    	    break;                    
                    	}
					}
				}
			}else 
//************************************************************************
			if(*old > 0){//release click
				if((*old > 2)&&(*old < 33)){
					msg = 2+i*5;//emit click
					if(system_state.keybord.settings){
                    	switch (msg){
	                    	case EVNT_UP_BTN_CLICK:
								if(system_state.keybord.settings->up_click_cb)system_state.keybord.settings->up_click_cb();
                        		break;
                    		case EVNT_ENTER_BTN_CLICK:
								if(system_state.keybord.settings->enter_click_cb)system_state.keybord.settings->enter_click_cb();
	                        	break;
    	                	case EVNT_DOWN_BTN_CLICK:
								if(system_state.keybord.settings->down_click_cb)system_state.keybord.settings->down_click_cb();
        	                	break;                    
                    	}
					}
				}
				if(*old > 2) *old = 3;
				*old = *old - 1;
				if(*old == 0){
					msg = 5+i*5;//emit release
					if(system_state.keybord.settings){
                    	switch (msg){
            	        	case EVNT_UP_BTN_RELEASE:
								if((system_state.keybord.up_hold_counter>2)&&(NULL == system_state.keybord.settings->up_3s_click_cb)){
									system_state.keybord.up_hold_counter = 1;
								}

								if((system_state.keybord.up_hold_counter>0)&&(system_state.keybord.up_hold_counter<3)){
	          						if(system_state.keybord.settings->up_1s_click_cb)system_state.keybord.settings->up_1s_click_cb();
    	    					} else{	
									if(system_state.keybord.up_hold_counter>2){
          								if(system_state.keybord.settings->up_3s_click_cb)system_state.keybord.settings->up_3s_click_cb();
        							}
								}
					        	system_state.keybord.up_hold_counter = 0;
                        		break;
                    		case EVNT_ENTER_BTN_RELEASE:
								if((system_state.keybord.enter_hold_counter>2)&&(NULL == system_state.keybord.settings->enter_3s_click_cb)){
									system_state.keybord.enter_hold_counter = 1;
								}
								if((system_state.keybord.enter_hold_counter>0)&&(system_state.keybord.enter_hold_counter<3)){
	          						if(system_state.keybord.settings->enter_1s_click_cb)system_state.keybord.settings->enter_1s_click_cb();
    	    					} else{	if(system_state.keybord.enter_hold_counter>2){
        	  								if(system_state.keybord.settings->enter_3s_click_cb)system_state.keybord.settings->enter_3s_click_cb();
        								}
								}
								system_state.keybord.enter_hold_counter = 0;
	                        	break;
    	                	case EVNT_DOWN_BTN_RELEASE:
								if((system_state.keybord.down_hold_counter>2)&&(NULL == system_state.keybord.settings->down_3s_click_cb)){
									system_state.keybord.down_hold_counter = 1;
								}
								if((system_state.keybord.down_hold_counter>0)&&(system_state.keybord.down_hold_counter<3)){
          							if(system_state.keybord.settings->down_1s_click_cb)system_state.keybord.settings->down_1s_click_cb();
        						} else{	if(system_state.keybord.down_hold_counter>2){
          									if(system_state.keybord.settings->down_3s_click_cb)system_state.keybord.settings->down_3s_click_cb();
        								}
								}
								system_state.keybord.down_hold_counter = 0;
        	                	break;                    
                    	}
					}
				}
			}
		}
		k_msleep(10);
	}
}
